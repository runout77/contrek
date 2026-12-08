/*
 * NodeCluster.h
 *
 * Copyright (c) 2025-2026 Emanuele Cesaroni
 *
 * Licensed under the GNU Affero General Public License v3 (AGPLv3).
 * See the LICENSE file in this directory for the full license text.
 */

#pragma once
#include <list>
#include <vector>
#include <deque>
#include <map>
#include <string>
#include <utility>
#include <cstdint>
#include "Lists.h"
#include "RectBounds.h"
#include "Polygon.h"

class Node;
struct Point;
struct pf_Options;
class PolygonFinder;

class NodeCluster {
 private:
  void plot_node(std::vector<Point>& sequence_coords, Node *node, Node *start_node, int versus, RectBounds& bounds, std::list<std::vector<Point>>& inners);
  Node* plot_inner_node(std::vector<Point>& sequence_coords, Node *node, int versus, Node *stop_at, Node *start_node, Node *initial_node);
  std::vector<Node*> plot_sequence;
  void clear_exverted_marks();
  void collect_exverted_points(Polygon& poly, Node* root_node, Node* next_node);
  void extract_exverted_rings(std::vector<Point>& sequence_coords, std::list<std::vector<Point>>& destination);
  List *inner_plot;
  List *inner_new;
  int versus_inverter[2];
  int count = 0;
  int nodes;
  int width;
  int height;
  PolygonFinder* finder;
  bool boundary_bounds(const RectBounds& bounds) const;

 public:
  std::vector<std::pair<Node*, uint32_t*>> marked_tangents;
  std::vector<Point> exverting_positions;
  int get_height() const { return height; }
  pf_Options *options;
  std::vector<std::pair<int, int>> treemap;  // [a,b] a = index of parent outer, b = index of inner of parent outer
  std::pair<int, int> test_in_hole_a(Node* node);
  std::pair<int, int> test_in_hole_o(Node* node);
  std::vector<std::deque<Node>> vert_nodes;
  void compress_coords(std::list<Polygon>& polygons, pf_Options options);
  List *root_nodes;
  std::list<Polygon> polygons;
  NodeCluster(int h, int w, pf_Options *options, PolygonFinder* finder);
  virtual ~NodeCluster();
  Node* add_node(int min_x, int max_x, int y, char name, int offset, unsigned int class_id = 0);
  void calc_root_nodes();
  void build_tangs_sequence();
  void plot(int versus);
  Lists lists;
  std::list<Node*>::iterator exam(std::list<Node*>::iterator inode, Node *node, Node *father, Node *root_node);
  std::vector<std::vector<Node*>> sequences;
};

#include "PolygonFinder.h"
