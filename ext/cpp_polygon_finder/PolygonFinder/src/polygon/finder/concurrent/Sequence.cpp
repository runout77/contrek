/*
 * Sequence.cpp
 *
 * Copyright (c) 2025-2026 Emanuele Cesaroni
 *
 * Licensed under the GNU Affero General Public License v3 (AGPLv3).
 * See the LICENSE file in this directory for the full license text.
 */

#include <string>
#include <utility>
#include <vector>
#include "Sequence.h"

std::string Sequence::toString() {
  std::string retme = "";
  this->each([&](QNode<Point>* pos) -> bool {
    retme += pos->payload.toString();
    return true;
  });
  return(retme);
}

void SequenceExverting::inject_exverted_points(const std::optional<std::vector<Point>>& points) {
  if (!points) return;
  for (const Point& p : *points) {
    exverted_points_.emplace(
      std::make_pair(p.x, p.y),
      nullptr);
  }
}

void SequenceExverting::add(QNode<Point>* node) {
  if (!node) return;

  const Point& point = node->payload;
  auto it = exverted_points_.find(std::make_pair(point.x, point.y));
  if (it != exverted_points_.end()) {
    if (QNode<Point>* first = it->second) {
      exverted_points_.erase(it);
      extract_inner(first);
    } else {
      it->second = node;
    }
  }
  Sequence::add(node);
}

void SequenceExverting::extract_inner(QNode<Point>* first) {
  QNode<Point>* previous = first->prev;

  if (previous) {
    previous->next = nullptr;
  } else {
    head = nullptr;
  }

  tail = previous;
  first->prev = nullptr;

  std::vector<Point> coordinates;
  int64_t area2 = 0;
  QNode<Point>* node = first;
  while (node) {
    coordinates.push_back(node->payload);
    if (node->next) {
      area2 += segment_area2(node->payload, node->next->payload);
    }
    node->owner = nullptr;
    node = node->next;
  }
  size -= coordinates.size();
  area2 += segment_area2(coordinates.back(), coordinates.front());
  if ((area2 > 0) == positive_outer_) {
    extracted_outer_ = std::move(coordinates);
  } else {
    inner_sequences_.push_back(std::move(coordinates));
  }
}

std::optional<std::vector<Point>> SequenceExverting::residual_exverted_points() const {
  std::vector<Point> points;

  points.reserve(exverted_points_.size());
  for (const auto& entry : exverted_points_) {
    points.emplace_back(entry.first.first, entry.first.second);
  }
  return points;
}

int64_t SequenceExverting::segment_area2(const Point& a, const Point& b) {
  return static_cast<int64_t>(a.x) * b.y - static_cast<int64_t>(b.x) * a.y;
}

std::vector<Point> SequenceExverting::finalize() {
  if (extracted_outer_) {
    inner_sequences_.push_back(to_vector());
    return std::move(*extracted_outer_);
  }
  return to_vector();
}

void SequenceExverting::append(Queueable<Point>& q) {
  if (exverted_points_.empty()) {
    Sequence::append(q);
    return;
  }
  while (q.head) {
    add(q.head);
  }
}
