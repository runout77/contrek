# frozen_string_literal: true

module Contrek
  module Finder
    class Node
      include Listable

      attr_reader :min_x, :max_x, :y, :name, :tangs_sequence, :tangs_count, :data_pointer,
        :upper_start, :upper_end, :lower_start, :lower_end, :class_id
      attr_accessor :track, :abs_x_index, :outer_index, :inner_index, :inner_left_index, :inner_right_index,
        :last_exverteds

      T_UP = -1
      T_DOWN = 1
      OMAX = 1 << 0
      OMIN = 1 << 1
      IMAX = 1 << 2
      IMIN = 1 << 3
      OCOMPLETE = OMIN | OMAX

      TURN_MAX = IMAX | OMAX
      TURN_MIN = IMIN | OMIN

      # 0 = outer
      # 1 = inner
      TURNER = [[OMAX, OMIN], [TURN_MAX, TURN_MIN]]

      OUTER = 0
      INNER = 1

      def initialize(cluster, min_x, max_x, y, name, connectivity_offset = 0, class_id = 0)
        @name = name
        @class_id = class_id
        @min_x = min_x
        @max_x = max_x + 1
        @y = y
        @tangs_sequence = nil
        @tangs_count = 0
        @track = 0
        @abs_x_index = 0
        @data_pointer = cluster.lists.get_data_pointer
        @outer_index = -1
        @inner_index = -1
        @inner_left_index = -1
        @inner_right_index = -1
        @upper_start = Float::INFINITY
        @upper_end = -1
        @lower_start = Float::INFINITY
        @lower_end = -1
        @cluster = cluster
        @last_exverteds = []
        cluster.add_node(self, connectivity_offset)
      end

      def inspect
        "#<#{self.class} id:#{@id} name:\"#{@name}\">"
      end

      def get_tangent_node_by_virtual_index(virtual_index)
        return nil if virtual_index.nil?
        if virtual_index < 0
          @cluster.vert_nodes[y + T_UP][-(virtual_index + 1)]
        else
          @cluster.vert_nodes[y + T_DOWN][virtual_index]
        end
      end

      def nw_point
        {x: min_x, y: y}
      end

      def ne_point
        {x: max_x, y: y}
      end

      def se_point
        {x: max_x, y: y + 1}
      end

      def sw_point
        {x: min_x, y: y + 1}
      end

      def my_next(last, versus, mode, planar, mark_exverted = true)
        virtual_index = (last.y < y) ? -(last.abs_x_index + 1) : last.abs_x_index
        last_node_index = @tangs_sequence.index(virtual_index)

        case mode
        when :outer
          if versus == :o
            (last_node_index == tangs_sequence.size - 1) ? last_node_index = 0 : last_node_index += 1
          else
            (last_node_index == 0) ? last_node_index = tangs_sequence.size - 1 : last_node_index -= 1
          end

        when :inner
          if versus == :o
            (last_node_index == 0) ? last_node_index = tangs_sequence.size - 1 : last_node_index -= 1
          else
            (last_node_index == tangs_sequence.size - 1) ? last_node_index = 0 : last_node_index += 1
          end
        end
        mynext = get_tangent_node_by_virtual_index(@tangs_sequence.at(last_node_index))

        if mode == :outer && planar
          while exverted_with?(mynext)
            if last_exverteds.delete(@tangs_sequence[last_node_index])
              @cluster.exverting_positions << exverted_pos(mynext)
            else
              mynext.last_exverteds << ((y < mynext.y) ? -(abs_x_index + 1) : abs_x_index)
              @cluster.marked_nodes << mynext
            end
            last_node_index = if versus == :o
              (last_node_index + 1) % tangs_sequence.size
            else
              (last_node_index - 1) % tangs_sequence.size
            end
            mynext = get_tangent_node_by_virtual_index(@tangs_sequence.at(last_node_index))
          end
        end

        if mode == :inner && planar
          while exverted_with?(mynext)
            if mark_exverted
              if last_exverteds.include?(@tangs_sequence[last_node_index])
                @cluster.exverting_positions << exverted_pos(mynext)
              end
              mynext.last_exverteds << ((y < mynext.y) ? -(abs_x_index + 1) : abs_x_index)
              @cluster.marked_nodes << mynext
            end
            last_node_index = if versus == :a
              (last_node_index + 1) % tangs_sequence.size
            else
              (last_node_index - 1) % tangs_sequence.size
            end
            mynext = get_tangent_node_by_virtual_index(@tangs_sequence.at(last_node_index))
          end
        end

        mynext
      end

      def assign_lateral_inner_index(my_prev_node, end_node, versus)
        is_moving_up = y > my_prev_node.y
        is_forward = (versus == :a)
        first_is_max = (is_moving_up == is_forward)
        if first_is_max
          self.inner_right_index = end_node.inner_index
        else
          self.inner_left_index = end_node.inner_index
        end
      end

      def coords_entering_to(enter_to, enter_mode, tracking)
        tg_index = (enter_to.y < y) ? -(enter_to.abs_x_index + 1) : enter_to.abs_x_index

        if tg_index < 0
          node_up = @cluster.vert_nodes[y + T_UP][-(tg_index + 1)]
          if enter_mode == :a
            enter_to.track |= TURNER[tracking][OMAX - 1]
            point = node_up.se_point
          else
            enter_to.track |= TURNER[tracking][OMIN - 1]
            point = node_up.sw_point
          end
        else
          node_down = @cluster.vert_nodes[y + T_DOWN][tg_index]
          if enter_mode == :a
            enter_to.track |= TURNER[tracking][OMIN - 1]
            point = node_down.nw_point
          else
            enter_to.track |= TURNER[tracking][OMAX - 1]
            point = node_down.ne_point
          end
        end
        point
      end

      def track_uncomplete
        (@track & OCOMPLETE) != OCOMPLETE
      end

      def track_complete
        (@track & OCOMPLETE) == OCOMPLETE
      end

      def add_intersection(other_node, other_node_index)
        if other_node.y < y
          @upper_start = other_node_index if other_node_index < @upper_start
          @upper_end = other_node_index if other_node_index > @upper_end
        else
          @lower_start = other_node_index if other_node_index < @lower_start
          @lower_end = other_node_index if other_node_index > @lower_end
        end
      end

      def precalc_tangs_sequences(cluster:)
        @tangs_sequence = []
        if @upper_end >= 0
          (@upper_start..@upper_end).each do |upper_pos|
            if cluster.vert_nodes[@y + T_UP][upper_pos].class_id == class_id
              @tangs_sequence << -(upper_pos + 1)
            end
          end
        end

        if @lower_end >= 0
          @lower_end.downto(@lower_start).each do |lower_pos|
            if cluster.vert_nodes[@y + T_DOWN][lower_pos].class_id == class_id
              @tangs_sequence << lower_pos
            end
          end
        end
        @tangs_count = tangs_sequence.size
      end

      def first_valid_tangent(versus, planar)
        index = (versus == :a) ? tangs_sequence.size - 1 : 0
        step = (versus == :a) ? -1 : 1
        while index >= 0 && index < tangs_sequence.size
          node = get_tangent_node_by_virtual_index(tangs_sequence[index])
          return node if !planar || !exverted_with?(node)
          index += step
        end
        nil
      end

      def exverted_position_at(tangent_index)
        exverted_pos(get_tangent_node_by_virtual_index(tangent_index))
      end

      def exverted_with?(other_node)
        max_x == other_node.min_x || min_x == other_node.max_x
      end

      private

      def exverted_pos(other_node)
        {x: (max_x == other_node.min_x) ? max_x : min_x,
         y: (@y > other_node.y) ? @y : other_node.y}
      end
    end
  end
end
