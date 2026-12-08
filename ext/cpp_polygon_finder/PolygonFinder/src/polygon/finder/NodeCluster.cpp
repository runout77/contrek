/*
 * NodeCluster.cpp
 *
 * Copyright (c) 2025-2026 Emanuele Cesaroni
 *
 * Licensed under the GNU Affero General Public License v3 (AGPLv3).
 * See the LICENSE file in this directory for the full license text.
 */

#include <iostream>
#include <list>
#include <algorithm>
#include <map>
#include <string>
#include <vector>
#include <utility>
#include <deque>
#include <stdexcept>
#include <iterator>
#include "NodeCluster.h"
#include "Node.h"
#include "RectBounds.h"
#include "../reducers/UniqReducer.h"
#include "../reducers/LinearReducer.h"
#include "../reducers/RasterReducer.h"
#include "../reducers/DouglasPeuckerReducer.h"
#include "../reducers/VisvalingamReducer.h"

NodeCluster::NodeCluster(int h, int w, pf_Options *options, PolygonFinder* finder) {
  versus_inverter[Node::O] = Node::A;
  versus_inverter[Node::A] = Node::O;
  this->options = options;
  this->height = h;
  this->width = w;
  this->nodes = 0;
  this->finder = finder;
  this->vert_nodes.resize(h);
  this->root_nodes = this->lists.add_list();
  this->inner_plot = this->lists.add_list();
  this->inner_new = this->lists.add_list();
  this->plot_sequence.reserve(1024);
}

NodeCluster::~NodeCluster() {
}

void NodeCluster::compress_coords(std::list<Polygon>& polygons, pf_Options options) {
  if (!(options.any_compression())) return;

  auto compress_sequence = [&](std::vector<Point>& points_vec) {
    if (points_vec.empty()) return;

    if (options.compress_uniq) {
      UniqReducer uniq_reducer(points_vec);
      uniq_reducer.reduce();
    }
    if (options.compress_linear) {
      LinearReducer linear_reducer(points_vec);
      linear_reducer.reduce();
    }
    if (options.compress_raster) {
      RasterReducer raster_reducer(points_vec, this->options->versus);
      raster_reducer.reduce();
    }
    if (options.compress_visvalingam) {
      VisvalingamReducer vis_reducer(points_vec, options.compress_visvalingam_tolerance);
      vis_reducer.reduce();
    }
    if (options.compress_douglas_peucker) {
      DouglasPeuckerReducer douglas_peucker_reducer(points_vec);
      douglas_peucker_reducer.reduce();
    }
  };
  for (auto &poly : polygons) {
    compress_sequence(poly.outer);
    for (auto &inner_seq : poly.inner) {
        compress_sequence(inner_seq);
    }
  }
}

void NodeCluster::plot(int versus) {
  int inner_v = versus_inverter[versus];
  int index_order = 0;

  while (root_nodes->size() > 0)
  { Node *root_node = reinterpret_cast<Node*>(root_nodes->shift());
    root_node->outer_index = index_order;
    this->plot_sequence.clear();
    this->plot_sequence.push_back(root_node);
    Polygon poly;
      poly.class_id = root_node->class_id;
      Node *next_node = nullptr;
      if ((root_node)->tangs_sequence.size() > 0)  // front() or back() on empty list is undefined
      { next_node = root_node->first_valid_tangent(versus, options->topology == Topology::PLANAR);
      }
      if (next_node != nullptr)
      { Point beginning_point;
        beginning_point = versus == Node::A ? root_node->nw_point() : root_node->ne_point();
        poly.bounds.expand(beginning_point.x, beginning_point.y);
        poly.outer.push_back(beginning_point);

        Point p = next_node->coords_entering_to(root_node, versus_inverter[versus], Node::OUTER);
        poly.bounds.expand(p.x, p.y);
        poly.outer.push_back(p);
      }

      if ((this->nodes > 0) && (next_node != nullptr))
      { plot_node(poly.outer, next_node, root_node, versus, poly.bounds, poly.inner);
      }

      if (next_node == nullptr) {
        if (versus == Node::A) {
          Point nw_point = root_node->nw_point();
          poly.bounds.expand(nw_point.x, nw_point.y);
          poly.outer.push_back(nw_point);
          poly.outer.push_back(root_node->sw_point());
          Point se_point = root_node->se_point();
          poly.bounds.expand(se_point.x, se_point.y);
          poly.outer.push_back(se_point);
          poly.outer.push_back(root_node->ne_point());
        } else {
          Point ne_point = root_node->ne_point();
          poly.bounds.expand(ne_point.x, ne_point.y);
          poly.outer.push_back(ne_point);
          poly.outer.push_back(root_node->se_point());
          Point sw_point = root_node->sw_point();
          poly.bounds.expand(sw_point.x, sw_point.y);
          poly.outer.push_back(sw_point);
          poly.outer.push_back(root_node->nw_point());
        }
      }

      if (poly.outer.size() > 0)
      { if (options->topology == Topology::PLANAR &&
            options->return_exverted_points &&
            boundary_bounds(poly.bounds)) {
          collect_exverted_points(poly, root_node, next_node);
        }
        clear_exverted_marks();
        this->polygons.push_back(std::move(poly));
        this->sequences.push_back(std::move(this->plot_sequence));

        int index_inner = 0;
        while (inner_plot->size() > 0)
        { this->plot_sequence.clear();
          std::vector<Point> inner_sequence;
          std::list<Node*>::iterator first_i;
          Node *first = nullptr;

          Listable *act = inner_plot->first();
          do
          { auto act_node = (reinterpret_cast<Node*>(act));
            if (act_node->tangs_count <= 2 && act_node->track != 0)
            { first = act_node;
              break;
            }
          }while((act = act->data_pointer[inner_plot->get_id()].next) != nullptr);

          if (first == nullptr) first = reinterpret_cast<Node*>(inner_plot->first());

          plot_sequence.push_back(first);
          inner_plot->remove(first);
          root_nodes->remove(first);

          first->inner_index = index_inner;

          Node* next_node = nullptr;

          if (first->get_trackmax()) {
            if (inner_v == Node::A) {
              if (first->upper_end >= 0) next_node = &this->vert_nodes[first->y + Node::T_UP][first->upper_start];
            } else {
              if (first->lower_end >= 0) next_node = &this->vert_nodes[first->y + Node::T_DOWN][first->lower_start];
            }
          } else {
            if (inner_v == Node::A) {
              if (first->lower_end >= 0) next_node = &this->vert_nodes[first->y + Node::T_DOWN][first->lower_end];
            } else {
              if (first->upper_end >= 0) next_node = &this->vert_nodes[first->y + Node::T_UP][first->upper_end];
            }
          }

          if (next_node != nullptr && options->topology == Topology::PLANAR) {
            if (first->exverted_with(next_node)) {
              auto& reverse = next_node->tangs_sequence[next_node->find_tangent_index(first)];
              if (!(reverse & Node::TANG_EXVERTED)) {
                marked_tangents.emplace_back(next_node, &reverse);
                reverse |= Node::TANG_EXVERTED;
              }
              next_node = first->my_next(next_node, inner_v, Node::INNER, true, true);
            }
          }

          if (next_node != nullptr)
          { inner_sequence.push_back(next_node->coords_entering_to(first, inner_v, Node::INNER));
            Node* last_node = plot_inner_node(inner_sequence, next_node, inner_v, first, root_node, next_node);
            Point last_coord = last_node->coords_entering_to(first, versus_inverter[inner_v], Node::INNER);
            if (inner_sequence.back() != last_coord) {
              inner_sequence.push_back(last_coord);
            }

            if (options->topology == Topology::PLANAR) {
              for (const uint32_t tangent : first->tangs_sequence) {
                if (!(tangent & Node::TANG_EXVERTED)) continue;
                Node* other_node = first->get_tangent_node_by_virtual_index(tangent);
                const Point position = first->exverted_pos(other_node);
                auto start = std::find(inner_sequence.begin(), inner_sequence.end(), position);
                if (start == inner_sequence.end()) continue;
                auto end = std::find(inner_sequence.rbegin(), inner_sequence.rend(), position);
                if (start == std::prev(end.base())) continue;
                polygons.back().inner.emplace_back(std::next(start), end.base());
                inner_sequence.erase(std::next(start), end.base());
              }
            }
          }
          this->polygons.back().inner.push_back(std::move(inner_sequence));
          this->inner_plot->grab(this->inner_new);
          index_inner++;
        }
      } else {
        this->plot_sequence.clear();
      }
      if (this->options->treemap)
      { this->treemap.push_back(versus == Node::A ? this->test_in_hole_a(root_node) : this->test_in_hole_o(root_node));
      }
      index_order++;
  }
}

void NodeCluster::plot_node(std::vector<Point>& sequence_coords, Node *node, Node *start_node, int versus, RectBounds& bounds, std::list<std::vector<Point>>& inners) {
  Node *current_node = node;

  while (current_node != nullptr) {
    root_nodes->remove(current_node);
    current_node->outer_index = start_node->outer_index;

    Node *last_node = plot_sequence.back();
    Node *next_node = current_node->my_next(last_node, versus, Node::OUTER, options->topology == Topology::PLANAR);

    plot_sequence.push_back(current_node);

    bool plot = true;
    if (next_node->y == last_node->y) {
      plot = (current_node->first_valid_tangent(versus, options->topology == Topology::PLANAR) == next_node);
    }
    if (plot) {
      Point start_coord = last_node->coords_entering_to(current_node, versus, Node::OUTER);
      if (sequence_coords.back() != start_coord) {
        bounds.expand(start_coord.x, start_coord.y);
        sequence_coords.push_back(start_coord);
      }
      bool final_step = current_node == start_node && current_node->track_complete();
      if (next_node->y == last_node->y) {
        Point pt_a, pt_b;
        if (next_node->y < current_node->y) {
          pt_a = current_node->se_point();
          pt_b = current_node->sw_point();
        } else {
          pt_a = current_node->nw_point();
          pt_b = current_node->ne_point();
        }
        Point first = (versus == Node::O) ? pt_a : pt_b;
        Point second = (versus == Node::O) ? pt_b : pt_a;
        sequence_coords.push_back(first);
        bounds.expand(first.x, first.y);
        if (!final_step) {
          sequence_coords.push_back(second);
          bounds.expand(second.x, second.y);
        }
      }

      if (!final_step) {
        Point end_coord = next_node->coords_entering_to(current_node, versus_inverter[versus], Node::OUTER);
        sequence_coords.push_back(end_coord);
        bounds.expand(end_coord.x, end_coord.y);
      }

      if (current_node != start_node) {
        inner_plot->contains(current_node) ? inner_plot->remove(current_node) : inner_plot->push_back(current_node);
        if (last_node->y == next_node->y) {
          inner_plot->contains(current_node) ? inner_plot->remove(current_node) : inner_plot->push_back(current_node);
        }
      }
    }

    extract_exverted_rings(sequence_coords, inners);

    if (current_node == start_node && current_node->track_complete()) {
      break;
    }
    current_node = next_node;
  }
}

Node* NodeCluster::plot_inner_node(std::vector<Point>& sequence_coords, Node *node, int versus, Node *stop_at, Node *start_node, Node *initial_node) {
  Node *current_node = node;

  while (current_node != nullptr) {
    current_node->outer_index = start_node->outer_index;
    root_nodes->remove(current_node);
    inner_plot->remove(current_node);

    Node *last_node = plot_sequence.back();
    Node *next_node = current_node->my_next(last_node, versus, Node::INNER, options->topology == Topology::PLANAR);
    plot_sequence.push_back(current_node);

    bool plot = true;
    if (next_node->y == last_node->y) {
      Node* n = current_node->first_valid_tangent(versus_inverter[versus], options->topology == Topology::PLANAR);
      plot = (n == next_node);
    }
    if (plot) {
      current_node->assign_lateral_inner_index(last_node, stop_at, versus);
      Point first_point = last_node->coords_entering_to(current_node, versus_inverter[versus], Node::INNER);
      if (sequence_coords.back() != first_point) {
        sequence_coords.push_back(first_point);
      }
      if (next_node->y == last_node->y) {
        Point pt_a, pt_b;
        if (next_node->y < current_node->y) {
          pt_a = current_node->sw_point();
          pt_b = current_node->se_point();
        } else {
          pt_a = current_node->ne_point();
          pt_b = current_node->nw_point();
        }
        if (versus == Node::O) {
          sequence_coords.push_back(pt_a);
          sequence_coords.push_back(pt_b);
        } else {
          sequence_coords.push_back(pt_b);
          sequence_coords.push_back(pt_a);
        }
      }
      sequence_coords.push_back(next_node->coords_entering_to(current_node, versus, Node::INNER));
    }

    extract_exverted_rings(sequence_coords, polygons.back().inner);

    if (current_node->track_uncomplete()) {
      this->inner_new->push_back(current_node);
    } else {
      inner_new->remove(current_node);
    }
    if (next_node == stop_at && stop_at->my_next(current_node, versus, Node::INNER, options->topology == Topology::PLANAR, false) == initial_node) {
      if (plot) {
        next_node->assign_lateral_inner_index(current_node, stop_at, versus);
      }
      break;
    }
    current_node = next_node;
  }
  return current_node;
}

Node* NodeCluster::add_node(int min_x, int max_x, int y, char name, int offset, unsigned int class_id) {
  if (options->topology == Topology::PLANAR) offset = 1;
  vert_nodes[y].emplace_back(min_x, max_x, y, this, name, class_id);

  Node& node = vert_nodes[y].back();
  node.abs_x_index = vert_nodes[y].size() - 1;
  this->nodes++;

  root_nodes->push_back(&node);

  if (y > 0) {
    std::deque<Node>& up_nodes = vert_nodes[y - 1];
    if (!up_nodes.empty()) {
      auto it = std::lower_bound(up_nodes.begin(), up_nodes.end(), node.min_x,
        [&](const Node& a, int val) {
          return ((a.max_x - 1 + offset) < val);
        });

      while (it != up_nodes.end()) {
        if ((it->min_x - offset) > (node.max_x - 1)) break;
        if (!this->options->multiclass || node.class_id == it->class_id) {
          node.add_intersection(*it, it->abs_x_index);
          it->add_intersection(node, node.abs_x_index);
        }
        ++it;
      }
    }
  }
  return &node;
}

std::pair<int, int> NodeCluster::test_in_hole_a(Node* node)
{ if (node->outer_index > 0)
  { int start_left = node->abs_x_index - 1;
    auto& row = this->vert_nodes[node->y];
    int row_size = static_cast<int>(row.size());
    if (start_left < 0 && row_size > 0) {
      start_left = row_size - 1;
    }
    do {
      Node* prev = &this->vert_nodes[node->y][start_left];
      int cindex = prev->outer_index;
      if ((cindex < node->outer_index) && (prev->track & Node::IMAX))
      { unsigned int start_right = node->abs_x_index;
        unsigned int line_size = this->vert_nodes[node->y].size();
        while (++start_right != line_size)
        { Node* tnext = &this->vert_nodes[node->y][start_right];
          if (tnext->outer_index == cindex) {
            if (tnext->track & Node::IMIN) return {cindex, prev->inner_right_index == -1 ? prev->inner_left_index : prev->inner_right_index};
            else                           return {-1, -1};
          }
        }
      }
    } while (--start_left >= 0);
  }
  return {-1, -1};
}

std::pair<int, int> NodeCluster::test_in_hole_o(Node* node)
{ auto& line = this->vert_nodes[node->y];
  const unsigned int line_size = line.size();
  if (node->outer_index == 0 || &line.back() == node) return {-1, -1};
  unsigned int start_left = node->abs_x_index + 1;
  do {
    Node* prev = &line[start_left];
    int cindex = prev->outer_index;
    if (cindex < node->outer_index && (prev->track & Node::IMIN))
    { int start_right = node->abs_x_index;
      while (--start_right >= 0) {
        Node* tnext = &line[start_right];
        if (tnext->outer_index == cindex) {
          if (tnext->track & Node::IMAX) return {cindex, prev->inner_left_index == -1 ? prev->inner_right_index : prev->inner_left_index};
          else                           return {-1, -1};
        }
      }
    }
  } while (++start_left != line_size);
  return {-1, -1};
}

void NodeCluster::build_tangs_sequence() {
  for (int y = 0; y < static_cast<int>(vert_nodes.size()); y++) {
    for (Node& node : vert_nodes[y]) {
      node.precalc_tangs_sequences(*this);
    }
  }
}

void NodeCluster::clear_exverted_marks() {
  for (const auto& entry : marked_tangents) {
    *entry.second &= ~Node::TANG_EXVERTED;
  }
  marked_tangents.clear();
}

void NodeCluster::extract_exverted_rings(std::vector<Point>& sequence_coords, std::list<std::vector<Point>>& destination) {
  for (const Point& position : exverting_positions) {
    auto first = std::find(sequence_coords.begin(), sequence_coords.end(), position);
    auto last = std::find(sequence_coords.rbegin(), sequence_coords.rend(), position);
    destination.emplace_back(std::next(first), last.base());
    sequence_coords.erase(std::next(first), last.base());
  }
  exverting_positions.clear();
}

void NodeCluster::collect_exverted_points(Polygon& poly, Node* root_node, Node* next_node) {
  auto& points = poly.exverted_points.emplace();
  auto add_point = [&](const Point& point) {
    if (std::find(points.begin(), points.end(), point) == points.end()) {
      points.push_back(point);
    }
  };

  if (next_node == nullptr) {
    for (uint32_t tangent : root_node->tangs_sequence) {
      Node* other = root_node->get_tangent_node_by_virtual_index(tangent);
      add_point(root_node->exverted_pos(other));
    }
  } else {
    for (const auto& entry : marked_tangents) {
      Node* node = entry.first;
      uint32_t tangent = *entry.second;
      if (!(tangent & Node::TANG_EXVERTED)) continue;
      Node* other = node->get_tangent_node_by_virtual_index(tangent);
      add_point(node->exverted_pos(other));
    }
  }
}

bool NodeCluster::boundary_bounds(const RectBounds& bounds) const {
  if (finder->transpose()) {
    return bounds.min_y == 0 || bounds.max_y == get_height();
  }
  return bounds.min_x == finder->get_start_x() || bounds.max_x == finder->get_end_x();
}
