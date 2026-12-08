/*
 * Cluster.cpp
 *
 * Copyright (c) 2025-2026 Emanuele Cesaroni
 *
 * Licensed under the GNU Affero General Public License v3 (AGPLv3).
 * See the LICENSE file in this directory for the full license text.
 */

#include <vector>
#include <list>
#include <iostream>
#include <utility>
#include "Cluster.h"
#include "Shape.h"
#include "Polyline.h"
#include "Sequence.h"
#include "Cursor.h"
#include "../../CpuTimer.h"

Cluster::Cluster(Finder *finder, int height)
  : finder_(finder)
{ tiles_.reserve(2);  // only two (left|right)
  this->hub_ = new Hub(height + 1);
}

Cluster::~Cluster() {
  for (Tile* tile : tiles_) {
    delete tile;
  }
  delete this->hub_;
}

void Cluster::add(Tile* tile) {
  Tile* last_tile = tiles_.empty() ? nullptr : tiles_.back();
  tiles_.push_back(tile);
  tile->cluster = this;
  if (last_tile) {
    last_tile->next = last_tile->circular_next = tile;
    tile->prev = tile->circular_next = last_tile;
  }
}

void Cluster::list_to_string(std::vector<Point> list)
{ std::cout << "(" << &list << ") ";
  for (const Point& point : list) {
    std::cout << point.toString();
  }
  std::cout << std::endl;
}

Tile* Cluster::merge_tiles() {
  bool treemap = this->finder_->options().treemap;
  const bool planar = this->finder_->options().topology == Topology::PLANAR;
  const int versus = this->finder_->versus == -1
    ? this->finder_->options().versus
    : this->finder_->versus;
  const bool positive_outer = (versus == Node::A) == this->finder_->transpose();

  double tot_inner = 0;
  double tot_outer = 0;
  CpuTimer timer;

  std::vector<Shape*> new_shapes;
  std::vector<Shape*> detach_shapes;
  std::vector<InnerPolyline*> all_new_inner_polylines;

  timer.start();
  for (Tile* tile : tiles_) {
    for (Shape *shape : tile->shapes()) {
      if (shape->outer_polyline->is_on(Polyline::TRACKED_OUTER) || shape->outer_polyline->width() == 0) continue;
      if (shape->outer_polyline->boundary()) {
        shape->outer_polyline->partition();
      }
    }
  }
  tot_outer += timer.stop();

  for (Tile* tile : tiles_) {
    std::vector<Shape*>& src = tile->shapes();

    for (Shape* shape : src) {
      if (shape->outer_polyline->is_on(Polyline::TRACKED_OUTER) || shape->outer_polyline->width() == 0) {
        continue;
      }

      if (shape->outer_polyline->any_ancients) {
        Cursor cursor(*this, shape);
        timer.start();
        auto new_outer = cursor.join_outers(planar, positive_outer);
        auto outer_coordinates = new_outer->finalize();
        tot_outer += timer.stop();

        timer.start();
        std::vector<InnerPolyline*> new_inners = shape->inner_polylines;
        std::vector<InnerPolyline*> new_inner_polylines = cursor.join_inners(
          treemap,
          planar,
          positive_outer,
          new_outer->residual_exverted_points());
        for (auto& coordinates : new_outer->inner_sequences()) {
          new_inner_polylines.push_back(tile->shapes_pool->acquire_inner_polyline(std::move(coordinates), nullptr));
        }
        tot_inner += timer.stop();

        for (InnerPolyline* inner_polyline : new_inner_polylines) {
          new_inners.push_back(inner_polyline);
          if (treemap) {
            inner_polyline->compute_vertical_bounds();
            all_new_inner_polylines.push_back(inner_polyline);
          }
        }
        for (auto s : cursor.orphan_inners()) {
          new_inners.push_back(s);
        }
        shape->clear_inner();

        Polyline* polyline = tile->shapes_pool->acquire_polyline(
          tile, std::move(outer_coordinates), shape->outer_polyline->class_id(),
          std::nullopt, new_outer->residual_exverted_points());
        Shape* inserting_new_shape = tile->shapes_pool->acquire_shape(polyline, new_inners);
        new_shapes.push_back(inserting_new_shape);
        polyline->shape = inserting_new_shape;

        for (InnerPolyline* inner_polyline : new_inner_polylines) {
          inner_polyline->shape = inserting_new_shape;
        }
        if (treemap) {
          for (const auto merged_shape : cursor.shapes_sequence()) {
            merged_shape->merged_to_shape = inserting_new_shape;
          }
          InnerPolyline* inside_inner_polyline = shape->outer_polyline->inside_inner_polyline;
          if (inside_inner_polyline) {
            assign_ancestry(inserting_new_shape, inside_inner_polyline);
          }
        }
        for (const auto merged_shape : cursor.shapes_sequence()) {
          detach_shapes.push_back(merged_shape);
        }
      } else {
        if (treemap) {
          if (shape->fixed) {
            Shape* ms = shape->parent_shape()->merged_to_shape;
            if (ms) {
              shape->set_parent_shape(ms);
            }
          } else {
            is_children(shape, all_new_inner_polylines);
          }
        }
        new_shapes.push_back(shape);
      }
    }
  }
  Tile* first_tile = tiles_.front();
  Tile* last_tile = tiles_.back();
  double past_tot_outer = first_tile->benchmarks.outer + last_tile->benchmarks.outer;
  double past_tot_inner = first_tile->benchmarks.inner + last_tile->benchmarks.inner;
  Benchmarks b{
    tot_outer + past_tot_outer,
    tot_inner + past_tot_inner
  };

  Tile* tile = new Tile(
    this->finder_, first_tile->start_x(), last_tile->end_x(), first_tile->name() + last_tile->name(), first_tile->index() / 2, b, first_tile->order() + 1);

  tile->assign_shapes(new_shapes);
  for (const auto shape : detach_shapes) {
    shape->detach_from_pool();
  }
  for (Tile* old_tile : tiles_) {
    tile->adopt(old_tile);
  }
  return tile;
}

void Cluster::assign_ancestry(Shape *shape, InnerPolyline* inner_polyline)
{ shape->set_parent_shape(inner_polyline->shape);
  shape->parent_inner_polyline = inner_polyline;
  shape->fixed = true;
}

void Cluster::is_children(Shape* shape, std::vector<InnerPolyline*> inner_polylines) {
  int shape_max_y = shape->outer_polyline->max_y();
  int shape_min_y = shape->outer_polyline->min_y();
  for (InnerPolyline* inner_polyline : inner_polylines) {
    Bounds bounds = inner_polyline->vertical_bounds();
    int min_y = bounds.min;
    int max_y = bounds.max;
    if (shape_max_y < min_y || shape_min_y > max_y ) continue;
    if (shape->outer_polyline->within(inner_polyline->raw())) {
      assign_ancestry(shape, inner_polyline);
    }
  }
}
