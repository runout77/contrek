/*
 * CallbackStreamingMerger.cpp
 *
 * Copyright (c) 2025-2026 Emanuele Cesaroni
 *
 * Licensed under the GNU Affero General Public License v3 (AGPLv3).
 * See the LICENSE file in this directory for the full license text.
 */

#pragma once

#include <functional>
#include <list>
#include <utility>
#include <stdexcept>

#include "StreamingMerger.h"

class CallbackStreamingMerger : public StreamingMerger {
 public:
  using Callback = std::function<void(const std::list<Polygon>&)>;

 private:
  Callback callback;

 protected:
  void stream_raw_polygons(const std::list<Polygon>& polygons) override {
    if (!polygons.empty()) {
      callback(polygons);
    }
  }

  void write_header() override {}
  void write_footer() override {}
  void write_outer_polygon_start() override {}
  void write_outer_polygon_end() override {}
  void write_inner_polygon_start() override {}
  void write_inner_polygon_end() override {}

 public:
  CallbackStreamingMerger(int number_of_threads, const Options& options, Callback callback)
    : StreamingMerger(number_of_threads, options),
      callback(std::move(callback)) {
    if (!this->callback) {
      throw std::invalid_argument("Invalid callback.");
    }
  }
};
