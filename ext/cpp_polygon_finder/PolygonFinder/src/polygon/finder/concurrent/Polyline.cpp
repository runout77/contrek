/*
 * Polyline.cpp
 *
 * Copyright (c) 2025-2026 Emanuele Cesaroni
 *
 * Licensed under the GNU Affero General Public License v3 (AGPLv3).
 * See the LICENSE file in this directory for the full license text.
 */

#include <vector>
#include <limits>
#include <string>
#include <unordered_set>
#include <sstream>
#include <utility>
#include "Polyline.h"
#include "Tile.h"
#include "Shape.h"

Polyline::Polyline(ShapePool* shape_pool, Tile* tile,
                   std::vector<Point> polygon, const std::optional<RectBounds>& bounds,
                   unsigned int class_id, const std::optional<std::vector<Point>>& exverted_points)
: tile(tile),
  shape_pool(shape_pool),
  raw_(std::move(polygon)),
  exverted_points_(exverted_points),
  class_id_(class_id)
{ if (bounds.has_value()) {
    min_x =  bounds->min_x;
    max_x_ = bounds->max_x;
    min_y_ =  bounds->min_y;
    max_y_ = bounds->max_y;
  } else {
    this->find_boundary();  // TODO(ema): optimize when merging the bounds are the sum of the previouses
  }
  this->name = tile->shapes().size();
}

int Polyline::width() {
  if (raw_.empty()) return 0;
  return(max_x_ - min_x);
}

bool Polyline::boundary() {
  return( tile->tg_border(Point{min_x, 0}) || tile->tg_border(Point{max_x_, 0}));
}

void Polyline::find_boundary() {
  if (raw_.empty()) return;
  min_x =  std::numeric_limits<int>::max();
  max_x_ = -std::numeric_limits<int>::max();
  min_y_ =  std::numeric_limits<int>::max();
  max_y_ = -std::numeric_limits<int>::max();
  for (const Point& p : raw_) {
    int x = p.x;
    int y = p.y;
    if (x < min_x) min_x = x;
    if (x > max_x_) max_x_ = x;
    if (y < min_y_) min_y_ = y;
    if (y > max_y_) max_y_ = y;
  }
}

void Polyline::clear() {
  this->raw_.clear();
}

bool Polyline::is_empty() {
  return raw_.empty();
}

bool Polyline::vert_bounds_intersect(Bounds& vertical_bounds)
{ return !(this->max_y_ < vertical_bounds.min || vertical_bounds.max < this->min_y_);
}

bool Polyline::within(std::vector<Point>& points) {
  size_t n = points.size();
  if (n < 3) return false;
  const int tx = this->raw_[0].x;
  const int ty = this->raw_[0].y;
  bool inside = false;
  for (size_t i = 0, j = n - 1; i < n; j = i++) {
    const Point& pi = points[i];
    const Point& pj = points[j];
    if (((pi.y > ty) != (pj.y > ty)) &&
        (tx < (pj.x - pi.x) * (ty - pi.y) / (pj.y - pi.y) + pi.x)) {
      inside = !inside;
    }
  }
  return inside;
}

std::string Polyline::named() {
  if (this->named_.empty()) {
    std::stringstream ss;
    ss << "t" << this->tile->name() << "s" << this->name;
    if (this->boundary()) ss << "B";
    return ss.str();
  } else {
    return this->named_;
  }
}

void Polyline::fill_bounds(RectBounds& target_bounds) const {
  target_bounds.min_x = this->min_x;
  target_bounds.max_x = this->max_x_;
  target_bounds.min_y = this->min_y_;
  target_bounds.max_y = this->max_y_;
}
