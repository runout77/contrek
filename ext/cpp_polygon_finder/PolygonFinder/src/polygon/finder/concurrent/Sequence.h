/*
 * Sequence.h
 *
 * Copyright (c) 2025-2026 Emanuele Cesaroni
 *
 * Licensed under the GNU Affero General Public License v3 (AGPLv3).
 * See the LICENSE file in this directory for the full license text.
 */

#pragma once
#include <string>
#include <vector>
#include <map>
#include <optional>
#include <utility>
#include <cstdint>
#include "Queueable.h"
#include "../Node.h"
#include "Position.h"
#include "../Primitives.h"

class Shape;
class Sequence : public Queueable<Point>{
 public:
  Sequence() {}
  std::string toString();
  Shape* shape = nullptr;
  virtual void inject_exverted_points(const std::optional<std::vector<Point>>& ) {}
  virtual std::optional<std::vector<Point>> residual_exverted_points() const { return std::nullopt; }
  virtual std::vector<std::vector<Point>> inner_sequences() { return {}; }
  virtual std::vector<Point> finalize() { return to_vector(); }
};

class SequenceExverting : public Sequence {
 public:
  explicit SequenceExverting(bool positive_outer) : positive_outer_(positive_outer) {}
  void inject_exverted_points(const std::optional<std::vector<Point>>& points) override;
  void add(QNode<Point>* node) override;
  void append(Queueable<Point>& q) override;
  std::optional<std::vector<Point>> residual_exverted_points() const override;
  std::vector<Point> finalize() override;
  std::vector<std::vector<Point>> inner_sequences() override {
    return std::move(inner_sequences_);
  }

 private:
  bool positive_outer_;
  std::optional<std::vector<Point>> extracted_outer_;
  std::map<std::pair<int, int>, QNode<Point>*> exverted_points_;
  std::vector<std::vector<Point>> inner_sequences_;
  void extract_inner(QNode<Point>* first);
  static int64_t segment_area2(const Point& a, const Point& b);
};
