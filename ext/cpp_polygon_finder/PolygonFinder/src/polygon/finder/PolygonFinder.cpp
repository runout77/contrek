/*
 * PolygonFinder.cpp
 *
 * Copyright (c) 2025-2026 Emanuele Cesaroni
 *
 * Licensed under the GNU Affero General Public License v3 (AGPLv3).
 * See the LICENSE file in this directory for the full license text.
 */

#include <iostream>
#include <list>
#include <map>
#include <ctime>
#include <cmath>
#include <typeinfo>
#include <string>
#include <vector>
#include <utility>
#include "PolygonFinder.h"
#include "../bitmaps/Bitmap.h"
#include "../bitmaps/RawBitmap.h"

#include "../matchers/Matcher.h"
#include "../matchers/RGBMatcher.h"
#include "../matchers/RGBNotMatcher.h"
#include "NodeCluster.h"
#include "Node.h"
#include "FinderUtils.h"

PolygonFinder::PolygonFinder(Bitmap *bitmap,
                             Matcher *matcher,
                             Bitmap *,
                             const Options& options,
                             int start_x,
                             int end_x,
                             bool transpose)
    : start_x(start_x),
      end_x(end_x == -1 ? bitmap->w() : end_x),
      transpose_(transpose),
      incoming_options_(options),
      source_bitmap(bitmap),
      matcher(matcher)
{ this->rgb_matcher = dynamic_cast<RGBMatcher*>(matcher);
  FinderUtils::sanitize_options(this->options, options);

  this->processing_height = std::abs(this->options.processing_height == 0 ? source_bitmap->h() : this->options.processing_height);
  if (this->processing_height > source_bitmap->h()) {
    throw std::invalid_argument("Option processing_height must be less or equal than image height!");
  }
  this->node_cluster = new NodeCluster(this->processing_height, source_bitmap->w(), &this->options, this);

  //= SCAN ==============//
  cpu_timer.start();
  this->options.multiclass ? multiclass_scan() : scan();
  reports["scan"] = cpu_timer.stop();
  //=====================//

  //= BUILD_TANGS_SEQUENCE ===//
  cpu_timer.start();
  node_cluster->build_tangs_sequence();
  reports["build_tangs_sequence"] = cpu_timer.stop();
  //=====================//

  //= PLOT ===//
  cpu_timer.start();
  node_cluster->plot(this->options.versus);
  reports["plot"] = cpu_timer.stop();
  //=====================//

  //= COMPRESS_COORDS ===//
  cpu_timer.start();
  node_cluster->compress_coords(this->node_cluster->polygons, this->options);
  reports["compress"] = cpu_timer.stop();
  //=====================//
  reports["total"] = reports["scan"] + reports["build_tangs_sequence"] + reports["plot"] + reports["compress"];
}

std::list<ShapeLine*> *PolygonFinder::get_shapelines() {
  std::list<ShapeLine*> *sll = new std::list<ShapeLine*>();
  for (int line = 0; line < this->node_cluster->get_height(); line++) {
    for (Node& node : this->node_cluster->vert_nodes[line]) {
      ShapeLine *sl = new ShapeLine({node.min_x, node.max_x, node.y});
      sll->push_back(sl);
    }
  }
  return sll;
}

PolygonFinder::~PolygonFinder() {
  delete this->node_cluster;
}

void PolygonFinder::scan() {
  int bpp = this->source_bitmap->get_bytes_per_pixel();
  int offset = options.connectivity_offset || options.topology == Topology::PLANAR;

  RGBMatcher* rgb_m = dynamic_cast<RGBMatcher*>(this->matcher);

  if (bpp == 1) {
    auto fetcher = [](const unsigned char* p) { return static_cast<unsigned int>(p[0]); };
    if (rgb_m) run_loop(rgb_m, fetcher, offset);
    else       run_loop(this->matcher, fetcher, offset);
  } else {
    auto fetcher = [](const unsigned char* p) { return *reinterpret_cast<const uint32_t*>(p); };
    if (rgb_m) run_loop(rgb_m, fetcher, offset);
    else       run_loop(this->matcher, fetcher, offset);
  }
}

void PolygonFinder::multiclass_scan() {
  int bpp = this->source_bitmap->get_bytes_per_pixel();
  int offset = options.connectivity_offset || options.topology == Topology::PLANAR;

  if (bpp == 1) {
      auto fetcher = [](const unsigned char* p) { return static_cast<unsigned int>(p[0]); };
      run_multiclass_loop(fetcher, offset);
  } else {
      auto fetcher = [](const unsigned char* p) { return *reinterpret_cast<const uint32_t*>(p); };
      run_multiclass_loop(fetcher, offset);
  }
}

ProcessResult* PolygonFinder::process_info() {
  ProcessResult *pr = new ProcessResult();
  pr->groups = this->node_cluster->sequences.size();
  pr->benchmarks = std::move(this->reports);
  pr->treemap = this->node_cluster->treemap;
  pr->width = this->source_bitmap->w();
  pr->height = this->processing_height;
  pr->has_bounds = this->node_cluster->options->bounds;
  pr->versus = this->options.versus;
  pr->options = this->incoming_options_;
  pr->number_of_threads = 0;

  if (this->node_cluster->options->named_sequences && typeid(*this->source_bitmap) == typeid(Bitmap))
  { std::string sequence;
    int n = 0;
    for (const auto& seq_list : this->node_cluster->sequences) {
      std::string seq;
      for (Node* node : seq_list) {
        seq += node->name;
      }
      if (n != 0) sequence += '-';
      sequence += seq;
      n++;
    }
    pr->named_sequence = sequence;
  }
  else pr->named_sequence = "";
  pr->polygons = std::move(this->node_cluster->polygons);
  return(pr);
}

void ProcessResult::draw_on_bitmap(RawBitmap& bitmap) const {
  for (const auto& poly : polygons) {
    // --- OUTER ---
    if (!poly.outer.empty()) {
      for (size_t i = 0; i < poly.outer.size() - 1; ++i) {
        const Point& p1 = poly.outer[i];
        const Point& p2 = poly.outer[i+1];
        bitmap.draw_line(p1.x, p1.y, p2.x, p2.y, 255, 0, 0, 255);
      }
      const Point& last = poly.outer.back();
      const Point& first = poly.outer.front();
      bitmap.draw_line(last.x, last.y, first.x, first.y, 255, 0, 0, 255);
    }
    // --- INNER ---
    for (const auto& sequence : poly.inner) {
      if (sequence.empty()) continue;
      for (size_t i = 0; i < sequence.size() - 1; ++i) {
        const Point& p1 = sequence[i];
        const Point& p2 = sequence[i+1];
        bitmap.draw_line(p1.x, p1.y, p2.x, p2.y, 0, 128, 0, 255);
      }
      const Point& last = sequence.back();
      const Point& first = sequence.front();
      bitmap.draw_line(last.x, last.y, first.x, first.y, 0, 128, 0, 255);
    }
  }
}
