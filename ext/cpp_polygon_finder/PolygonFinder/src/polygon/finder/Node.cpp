/*
 * Node.cpp
 *
 * Copyright (c) 2025-2026 Emanuele Cesaroni
 *
 * Licensed under the GNU Affero General Public License v3 (AGPLv3).
 * See the LICENSE file in this directory for the full license text.
 */

#include <string.h>
#include <string>
#include <iostream>
#include <algorithm>
#include <limits>
#include <vector>
#include <list>
#include <stdexcept>
#include "Node.h"
#include "NodeCluster.h"

static const int TURNER[2][2] = {{Node::OMAX, Node::OMIN}, {Node::TURN_MAX, Node::TURN_MIN}};

Node::Node(int min_x, int max_x, int y, NodeCluster* cluster, char name, unsigned int class_id)
: class_id(class_id),
  cluster(cluster),
  min_x(min_x),
  max_x(max_x + 1) {
  this->y = y;
  this->name = name;
  this->tangs_count = 0;
  this->abs_x_index = 0;
  this->track = 0;
  this->outer_index = -1;
  this->inner_index = -1;
}

bool Node::get_trackmax() {
  return((this->track & OMAX) != 0);
}

bool Node::track_complete() {
  return((this->track & OCOMPLETE) == OCOMPLETE);
}

bool Node::track_uncomplete() {
  return((this->track & OCOMPLETE) != OCOMPLETE);
}

void Node::add_intersection(Node& other_node, int other_node_index) {
  if (other_node.y < this->y) {
    upper_start = std::min(upper_start, other_node_index);
    upper_end = std::max(upper_end, other_node_index);
  } else {
    lower_start = std::min(lower_start, other_node_index);
    lower_end = std::max(lower_end, other_node_index);
  }
}

void Node::precalc_tangs_sequences(NodeCluster& cluster) {
  this->tangs_sequence.clear();

  int lower_size = this->lower_end >= 0 ? (this->lower_end - this->lower_start + 1) : 0;
  int upper_size = this->upper_end >= 0 ? (this->upper_end - this->upper_start + 1) : 0;
  this->tangs_sequence.reserve(lower_size + upper_size);

  // --- CLOCKWISE (UP) ---
  for (int upper_pos = this->upper_start; upper_pos <= this->upper_end; upper_pos++) {
    if (cluster.vert_nodes[y + T_UP][upper_pos].class_id == this->class_id) {
      tangs_sequence.push_back(TANG_UP | static_cast<uint32_t>(upper_pos));
    }
  }

  // --- COUNTER-CLOCKWISE (DOWN) ---
  for (int lower_pos = this->lower_end; lower_pos >= this->lower_start; lower_pos--) {
    if (cluster.vert_nodes[y + T_DOWN][lower_pos].class_id == this->class_id) {
      tangs_sequence.push_back(lower_pos);
    }
  }
  this->tangs_count = this->tangs_sequence.size();
}

size_t Node::find_tangent_index(const Node* other_node) {
  uint32_t id = static_cast<uint32_t>(other_node->abs_x_index);
  if (other_node->y < y) id |= TANG_UP;
  auto it = std::find_if(tangs_sequence.begin(), tangs_sequence.end(),
    [id](uint32_t tangent) { return (tangent & TANG_ID) == id; });
  return static_cast<size_t>(it - tangs_sequence.begin());
}

Point Node::exverted_pos(const Node* other_node) const {
  return {max_x == other_node->min_x ? max_x : min_x, std::max(y, other_node->y)};
}

bool Node::exverted_with(const Node* other_node) const {
  return max_x == other_node->min_x || min_x == other_node->max_x;
}

Node* Node::first_valid_tangent(char versus, bool planar) {
  int index = (versus == Node::A) ? static_cast<int>(tangs_sequence.size()) - 1 : 0;
  int step = (versus == Node::A) ? -1 : 1;
  int size = static_cast<int>(tangs_sequence.size());

  while (index >= 0 && index < size) {
    Node* node = get_tangent_node_by_virtual_index(tangs_sequence[index]);
    if (!planar || !exverted_with(node)) {
      return node;
    }
    index += step;
  }
  return nullptr;
}

Node* Node::my_next(Node* last, int versus, int mode, bool planar, bool mark_exverted) {
  size_t index = find_tangent_index(last);
  const size_t size = tangs_sequence.size();
  const bool forward = (mode == OUTER) ? versus == O : versus == A;
  auto advance = [&]() {
    index = forward ? (index + 1 == size ? 0 : index + 1)
                    : (index == 0 ? size - 1 : index - 1);
  };
  advance();
  Node* next = get_tangent_node_by_virtual_index(tangs_sequence[index]);
  if (!planar) return next;

  for (size_t checked = 0; checked < size; ++checked) {
    if (!exverted_with(next)) return next;
    if (mark_exverted) {
      auto& tangent = tangs_sequence[index];
      const bool marked = (tangent & TANG_EXVERTED) != 0;
      if (marked) {
        cluster->exverting_positions.push_back(exverted_pos(next));
      }
      if (mode == OUTER && marked) {
        tangent &= ~TANG_EXVERTED;
      } else {
        auto& reverse = next->tangs_sequence[next->find_tangent_index(this)];
        if (!(reverse & TANG_EXVERTED)) {
          cluster->marked_tangents.emplace_back(next, &reverse);
          reverse |= TANG_EXVERTED;
        }
      }
    }
    advance();
    next = get_tangent_node_by_virtual_index(tangs_sequence[index]);
  }
  throw std::logic_error("No non-diagonal tangent during tracing");
}

Point Node::coords_entering_to(Node *enter_to, int mode, int tracking) {
  int tg_index = (enter_to->y < this->y) ? -(enter_to->abs_x_index + 1) : enter_to->abs_x_index;

  if (tg_index < 0) {
    Node& node_up = cluster->vert_nodes[y + T_UP][-(tg_index + 1)];
    if (mode == Node::A) {
      enter_to->track |= TURNER[tracking][OMAX - 1];
      return node_up.se_point();
    } else {
      enter_to->track |= TURNER[tracking][OMIN - 1];
      return node_up.sw_point();
    }
  } else {
    Node& node_down = cluster->vert_nodes[y + T_DOWN][tg_index];
    if (mode == Node::A) {
      enter_to->track |= TURNER[tracking][OMIN - 1];
      return node_down.nw_point();
    } else {
      enter_to->track |= TURNER[tracking][OMAX - 1];
      return node_down.ne_point();
    }
  }
}

Node* Node::get_tangent_node_by_virtual_index(uint32_t virtual_index) {
  return &cluster->vert_nodes[y + ((virtual_index & TANG_UP) ? T_UP : T_DOWN)]
                            [virtual_index & TANG_INDEX];
}

void Node::assign_lateral_inner_index(Node* my_prev_node, Node* end_node, int versus) {
  bool first_is_max = ((this->y > my_prev_node->y) == (versus == Node::A));
  if (first_is_max) {
    this->inner_right_index = end_node->inner_index;
  } else {
    this->inner_left_index = end_node->inner_index;
  }
}
