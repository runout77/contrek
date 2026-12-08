/*
 * Cursor.cpp
 *
 * Copyright (c) 2025-2026 Emanuele Cesaroni
 *
 * Licensed under the GNU Affero General Public License v3 (AGPLv3).
 * See the LICENSE file in this directory for the full license text.
 */

#include <algorithm>
#include <vector>
#include <utility>
#include <unordered_set>
#include <memory>
#include "Cursor.h"
#include "Polyline.h"
#include "InnerPolyline.h"

Cursor::Cursor(Cluster& cluster, Shape* shape)
: cluster(cluster), shape(shape) {
}

std::unique_ptr<Sequence> Cursor::join_outers(bool planar, bool positive_outer) {
  Polyline* outer_polyline = shape->outer_polyline;
  this->shapes_sequence_.push_back(this->shape);
  this->shapes_sequence_lookup.insert(this->shape);
  std::unique_ptr<Sequence> outer_joined_polyline;

  if (planar) {
    outer_joined_polyline = std::make_unique<SequenceExverting>(positive_outer);
  } else {
    outer_joined_polyline = std::make_unique<Sequence>();
  }

  outer_joined_polyline->inject_exverted_points(outer_polyline->exverted_points());

  std::vector<Part*> all_parts;
  this->traverse_outer(outer_polyline->parts().front(),
                       all_parts,
                       this->shapes_sequence_,
                       *outer_joined_polyline);

  if (outer_joined_polyline->head->payload == outer_joined_polyline->tail->payload &&
      this->cluster.tiles().front()->left() &&
      this->cluster.tiles().back()->right()) outer_joined_polyline->pop();

  for (Shape* shape : shapes_sequence_) {
    shape->outer_polyline->turn_on(Polyline::TRACKED_OUTER);
    if (shape == outer_polyline->shape) {
      continue;
    }
    orphan_inners_.insert(
        orphan_inners_.end(),
        shape->inner_polylines.begin(),
        shape->inner_polylines.end());
    shape->clear_inner();
  }
  return(outer_joined_polyline);
}

std::vector<InnerPolyline*> Cursor::join_inners(
    bool treemap,
    bool planar,
    bool positive_outer,
    const std::optional<std::vector<Point>>& exverted_points) {

  std::optional<std::vector<Point>> collected_exverted_points;
  if (planar) {
    collected_exverted_points = exverted_points;
    if (!collected_exverted_points) {
      collected_exverted_points.emplace();
    }
  }
  std::vector<InnerPolyline*> return_inner_polylines;

  for (size_t i = 0; i < shapes_sequence_.size(); ++i)
  { Shape* shape = shapes_sequence_[i];
    Polyline* polyline = shape->outer_polyline;
    for (Part* part : polyline->parts())
    { if (part->innerable())
      { std::vector<Part*> all_parts;
        std::vector<EndPoint*> tracked_end_points;
        traverse_inner(part, all_parts, tracked_end_points, collected_exverted_points);
        std::unique_ptr<Sequence> retme_sequence;
        if (planar) {
          retme_sequence = std::make_unique<SequenceExverting>(positive_outer);
        } else {
          retme_sequence = std::make_unique<Sequence>();
        }
        retme_sequence->inject_exverted_points(collected_exverted_points);
        for (Part* part : all_parts)
        { part->touch();
          retme_sequence->append(*part);
        }

        for (auto& coordinates : retme_sequence->inner_sequences()) {
          return_inner_polylines.push_back(
            polyline->tile->shapes_pool->acquire_inner_polyline(std::move(coordinates), nullptr));
        }

        InnerPolyline* inner_polyline = polyline->tile->shapes_pool->acquire_inner_polyline(retme_sequence.get());
        return_inner_polylines.push_back(inner_polyline);
        if (treemap) {
          mark_children(tracked_end_points, polyline, inner_polyline);
        }
      }
    }
  }
  return(return_inner_polylines);
}

void Cursor::traverse_outer(Part* start_part,
                            std::vector<Part*>& all_parts,
                            std::vector<Shape*>& shapes_sequence,
                            Sequence& outer_joined_polyline) {
  Part* act_part = start_part;

  while (act_part != nullptr) {
    Part* last_part = (!all_parts.empty()) ? all_parts.back() : nullptr;
    if (all_parts.empty() || last_part != act_part) {
      all_parts.push_back(act_part);
    }
    bool jumped_to_new_part = false;

    if (act_part->is(Part::EXCLUSIVE)) {
      if (act_part->size == 0) return;
      while (Position *position = act_part->next_position(nullptr)) {
        outer_joined_polyline.add(position);
      }
    } else {
      while (Position *new_position = static_cast<Position*>(act_part->iterator())) {
        if (outer_joined_polyline.size > 1 &&
            outer_joined_polyline.head->payload == new_position->payload &&
            act_part == all_parts.front()) {
          return;
        }
        new_position->end_point()->tracked_outer = true;
        int opposite_versus = -act_part->versus();
        auto& q_set = new_position->end_point()->queues();
        auto* act_part_polyline = act_part->polyline();
        auto it = std::find_if(q_set.begin(), q_set.end(), [&](Queueable<Point>* q) {
          Part* p = static_cast<Part*>(q);
          if (p->versus() != opposite_versus) {
            return false;
          }
          auto* polyline = p->polyline();
          return  polyline->tile != act_part_polyline->tile &&
                  polyline->class_id() == act_part_polyline->class_id();
        });

        Part* part = nullptr;
        if (it != q_set.end()) {
          part = static_cast<Part*>(*it);
        }
        if (part) {
          const auto n = all_parts.size();
          Part *last_last_part = n >= 2 ? all_parts[n - 2] : nullptr;
          if (last_last_part != part) {
            if (shapes_sequence_lookup.insert(part->polyline()->shape).second) {
              shapes_sequence.push_back(part->polyline()->shape);
              outer_joined_polyline.inject_exverted_points(part->polyline()->exverted_points());
            }
            part->next_position(new_position);
            act_part = part;
            jumped_to_new_part = true;
            break;
          }
        }
        act_part->next_position(nullptr);
      }
    }
    if (jumped_to_new_part) continue;
    Part* next_part = act_part->circular_next;
    next_part->rewind();
    act_part = next_part;
  }
}

void Cursor::traverse_inner(Part* act_part,
                            std::vector<Part*>& all_parts,
                            std::vector<EndPoint*>& tracked_end_points,
                            std::optional<std::vector<Point>>& exverted_points) {
  while (act_part != nullptr) {
    if (!all_parts.empty() && act_part == all_parts.front()) return;
    if (act_part->innerable()) {
      all_parts.push_back(act_part);
      bool jumped = false;
      while ((act_part = act_part->circular_next)) {
        if (act_part->innerable()) {
            all_parts.push_back(act_part);
        } else {
          if (act_part->head)
          { EndPoint* current_end_point = static_cast<Position*>(act_part->head)->end_point();
            for (auto dest_part_p : current_end_point->queues()) {
              Part* dest_part = static_cast<Part*>(dest_part_p);
              auto* source_polyline = act_part->polyline();
              auto* dest_polyline = dest_part->polyline();
              if ((dest_polyline->tile == source_polyline->tile) ||
                  dest_polyline->class_id() != source_polyline->class_id()) {
                continue;
              }
              int dest_part_versus = dest_part->versus();
              if (dest_part_versus != 0 && dest_part_versus == act_part->versus()) {
                continue;
              }

              tracked_end_points.push_back(current_end_point);
              Shape* shape = dest_part->polyline()->shape;
              if (!dest_part->polyline()->is_on(Polyline::TRACKED_OUTER))
              { if (exverted_points) {
                  const auto& points = dest_polyline->exverted_points();
                  if (points) {
                    exverted_points->insert(exverted_points->end(), points->begin(), points->end());
                  }
                }
                shapes_sequence_.push_back(shape);
                orphan_inners_.insert(
                  orphan_inners_.end(),
                  shape->inner_polylines.begin(),
                  shape->inner_polylines.end());
                shape->clear_inner();
              }
              dest_part->polyline()->turn_on(Polyline::TRACKED_OUTER);
              if (!dest_part->touched()) {
                dest_part->touch();

                act_part = dest_part->circular_next;
                jumped = true;
                break;
              }
            }
            if (jumped) break;
          }
          if (act_part->is(Part::SEAM)) {
            all_parts.push_back(act_part);
          }
        }
      }
      if (jumped) continue;
      break;
    } else if (act_part->next) {
      act_part = act_part->next;
      continue;
    }
    else break;
  }
}

void Cursor::mark_children(std::vector<EndPoint*>& end_points, const Polyline* outer_polyline, InnerPolyline* inner_polyline) {
  for (size_t i = 0; i + 1 < end_points.size(); i += 2) {
    const auto& a = end_points[i];
    const auto& b = end_points[i + 1];
    auto [y_min, y_max] = std::minmax(a->get_point().y, b->get_point().y);
    for (int y = y_min + 1; y < y_max; ++y) {
      EndPoint* end_point = this->cluster.hub()->get(y);
      if (end_point) {
        for (auto part_p : end_point->queues())
        { Part* part = static_cast<Part*>(part_p);
          if (part->polyline() != outer_polyline) {
            part->polyline()->inside_inner_polyline = inner_polyline;
          }
        }
      }
    }
  }
}
