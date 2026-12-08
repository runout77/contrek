/*
 * Cursor.h
 *
 * Copyright (c) 2025-2026 Emanuele Cesaroni
 *
 * Licensed under the GNU Affero General Public License v3 (AGPLv3).
 * See the LICENSE file in this directory for the full license text.
 */

#pragma once
#include <list>
#include <vector>
#include <unordered_set>
#include <memory>
#include <optional>
#include "../Primitives.h"
#include "Sequence.h"
#include "Cluster.h"
#include "Shape.h"
#include "Part.h"

class Cursor {
 public:
  Cursor(Cluster& cluster, Shape* shape);
  std::unique_ptr<Sequence> join_outers(bool planar = false, bool positive_outer = false);
  std::vector<InnerPolyline*> join_inners(
    bool treemap,
    bool planar = false,
    bool positive_outer = false,
    const std::optional<std::vector<Point>>& exverted_points = std::nullopt);
  std::list<InnerPolyline*> orphan_inners() { return orphan_inners_; }
  const std::vector<Shape*>& shapes_sequence() const { return shapes_sequence_; }

 private:
  Cluster& cluster;
  Shape* shape;
  std::vector<Shape*> shapes_sequence_;
  std::unordered_set<Shape*> shapes_sequence_lookup;
  std::list<InnerPolyline*> orphan_inners_;
  void traverse_outer(Part* act_part,
                      std::vector<Part*>& all_parts,
                      std::vector<Shape*>& shapes_sequence,
                      Sequence& outer_joined_polyline);
  void traverse_inner(Part* act_part,
                      std::vector<Part*> &all_parts,
                      std::vector<EndPoint*>& tracked_end_points,
                      std::optional<std::vector<Point>>& exverted_points);
  std::vector<Shape*> connect_missings(std::vector<Shape*> shapes_sequence, std::vector<Shape*> missing_shapes);
  void mark_children(std::vector<EndPoint*>& end_points, const Polyline* outer_polyline, InnerPolyline* inner_polyline);
};
