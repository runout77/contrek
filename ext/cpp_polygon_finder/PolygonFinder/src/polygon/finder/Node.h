/*
 * Node.h
 *
 * Copyright (c) 2025-2026 Emanuele Cesaroni
 *
 * Licensed under the GNU Affero General Public License v3 (AGPLv3).
 * See the LICENSE file in this directory for the full license text.
 */

#pragma once
#include <string>
#include <vector>
#include <list>
#include <limits>
#include <algorithm>
#include <map>
#include <cstring>
#include <cstddef>
#include <cstdint>
#include "List.h"

struct SmallVec {
  static constexpr int INLINE_CAP = 6;
  uint32_t  buf[INLINE_CAP];
  uint32_t* ptr = buf;
  int  sz = 0, cap = INLINE_CAP;
  uint32_t  front() const { return ptr[0]; }
  uint32_t  back()  const { return ptr[sz - 1]; }
  void push_back(uint32_t v) {
      if (sz == cap) {
          cap *= 2;
          uint32_t* np = new uint32_t[cap];
          std::memcpy(np, ptr, sz * sizeof(uint32_t));
          if (ptr != buf) delete[] ptr;
          ptr = np;
      }
      ptr[sz++] = v;
  }
  void reserve(int n) {
      if (n <= cap) return;
      uint32_t* np = new uint32_t[n];
      std::memcpy(np, ptr, sz * sizeof(uint32_t));
      if (ptr != buf) delete[] ptr;
      ptr = np; cap = n;
  }
  void clear() { sz = 0; }
  unsigned int size() const { return static_cast<unsigned int>(sz); }
  uint32_t& operator[](int i) { return ptr[i]; }
  uint32_t  operator[](int i) const { return ptr[i]; }
  uint32_t* begin() { return ptr; }
  uint32_t* end()   { return ptr + sz; }
  ~SmallVec() { if (ptr != buf) delete[] ptr; }
};

class NodeCluster;
struct Point {
  int x;
  int y;
  std::string toString() const {
    return "[x:" + std::to_string(x) + ",y:" + std::to_string(y) + "]";
  }
  bool operator==(const Point& other) const {
    return x == other.x && y == other.y;
  }
  bool operator!=(const Point& other) const {
    return !(*this == other);
  }
  Point(int x_, int y_) : x(x_), y(y_) {}
  Point() : x(0), y(0) {}
};

class Node : public  Listable {
 public:
  static const int T_UP = -1;
  static const int T_DOWN = 1;
  static const int O = 0;
  static const int A = 1;
  static const int OMAX = 1 << 0;
  static const int OMIN = 1 << 1;
  static const int IMAX = 1 << 2;
  static const int IMIN = 1 << 3;
  static const int OCOMPLETE = OMIN | OMAX;
  static const int TURN_MAX = IMAX | OMAX;
  static const int TURN_MIN = IMIN | OMIN;
  static const int OUTER = 0;
  static const int INNER = 1;

  int y;
  int abs_x_index;
  int tangs_count;
  int track;
  int outer_index, inner_index;
  int upper_start = std::numeric_limits<int>::max();
  int upper_end   = -1;
  int lower_start = std::numeric_limits<int>::max();
  int lower_end   = -1;
  unsigned int class_id;
  NodeCluster* cluster;
  void add_intersection(Node& other_node, int other_node_index);
  SmallVec tangs_sequence;
  Point coords_entering_to(Node *enter_to, int mode, int tracking);
  static constexpr uint32_t TANG_UP = 0x80000000u;
  static constexpr uint32_t TANG_EXVERTED = 0x40000000u;
  static constexpr uint32_t TANG_INDEX = 0x3FFFFFFFu;
  static constexpr uint32_t TANG_ID = TANG_UP | TANG_INDEX;
  Node* my_next(Node* last, int versus, int mode, bool planar, bool mark_exverted = true);
  size_t find_tangent_index(const Node* other_node);
  Point exverted_pos(const Node* other_node) const;
  Node* first_valid_tangent(char versus, bool planar);
  Node* get_tangent_node_by_virtual_index(uint32_t virtual_index);
  bool track_uncomplete();
  bool track_complete();
  bool get_trackmax();
  Point nw_point() { return {min_x, y}; }
  Point ne_point() { return {max_x, y}; }
  Point se_point() { return {max_x, y + 1}; }
  Point sw_point() { return {min_x, y + 1}; }

 public:
  int min_x, max_x;
  Node(int min_x, int max_x, int y, NodeCluster* cluster, char name, unsigned int class_id = 0);
  void precalc_tangs_sequences(NodeCluster& cluster);
  void assign_lateral_inner_index(Node* my_prev_node, Node* end_node, int versus);
  bool exverted_with(const Node* other_node) const;
  bool processed = false;
  char name;
  int inner_left_index = -1;
  int inner_right_index = -1;
};
