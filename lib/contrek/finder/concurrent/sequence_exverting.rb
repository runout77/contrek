# frozen_string_literal: true

module Contrek
  module Concurrent
    class SequenceExverting < Sequence
      attr_reader :inner_sequences

      def initialize(positive_outer)
        @positive_outer = positive_outer
        @extracted_outer = nil
        @exverted_points = {}
        @inner_sequences = []
        super()
      end

      def inject_exverted_points!(exverted_points)
        exverted_points&.each do |point|
          @exverted_points[point] ||= nil
        end
      end

      def add(node)
        point = node.payload
        if @exverted_points.key?(point)
          if (first = @exverted_points[point])
            @exverted_points.delete(point)
            extract_inner!(first)
          else
            @exverted_points[point] = node
          end
        end
        super
      end

      def residual_exverted_points
        @exverted_points.keys
      end

      def finalize!
        if @extracted_outer
          @inner_sequences << InnerPolyline.new(raw_coordinates: to_a)
          @extracted_outer
        else
          to_a
        end
      end

      def append(queueable)
        return super if @exverted_points.empty?
        while (node = queueable.head)
          add(node)
        end
      end

      private

      def segment_area2(a, b)
        a[:x] * b[:y] - b[:x] * a[:y]
      end

      def extract_inner!(first)
        previous = first.prev
        previous ? previous.next = nil : @head = nil
        @tail = previous
        first.prev = nil

        coordinates = []
        area2 = 0
        node = first

        while node
          coordinates << node.payload
          if node.next
            area2 += segment_area2(node.payload, node.next.payload)
          end
          node.owner = nil
          node = node.next
        end

        @size -= coordinates.size
        area2 += segment_area2(coordinates.last, coordinates.first)

        raise "Zero area ring" if area2.zero?
        if area2.positive? == @positive_outer
          raise "Multiple outer rings" if @extracted_outer
          @extracted_outer = coordinates
        else
          @inner_sequences << InnerPolyline.new(raw_coordinates: coordinates)
        end
      end
    end
  end
end
