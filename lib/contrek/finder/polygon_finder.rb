# frozen_string_literal: true

require "benchmark"

module Contrek
  module Finder
    class PolygonFinder
      def initialize(bitmap, matcher, test_bitmap = nil, options = {})
        @ori_options = options
        @options = {versus: :a, topology: :complementary}.merge(options)
        sanitize_options
        @source_bitmap = bitmap
        @processing_height = (options[:processing_height] || bitmap.h).abs
        raise ArgumentError, "Option processing_height must be less or equal than image height!" if @processing_height > bitmap.h

        @matcher = matcher

        @test_bitmap = test_bitmap
        @node_cluster = NodeCluster.new(@processing_height, self, @options)
        @reports = {}

        # 1 finds matching blocks
        @reports[:scan] = Benchmark.measure do
          @options[:multiclass] ? multiclass_scan : scan
        end

        # 2 builds relational spatially tree map
        @reports[:build_tangs_sequence] = Benchmark.measure do
          @node_cluster.build_tangs_sequence
        end

        # 3 plotting
        @reports[:plot] = Benchmark.measure do
          @node_cluster.plot(@test_bitmap)
        end

        # 4 compress
        @reports[:compress] = Benchmark.measure do
          if @options.has_key?(:compress)
            @node_cluster.compress_coords
          end
        end
      end

      def sanitize_options
        @options[:versus] = :a unless @options[:versus] == :a || @options[:versus] == :o
      end

      # infos
      def process_info
        metadata = {
          named_sequence: @node_cluster.sequences.map { |list| list.map(&:name).join }.join("-"),
          groups: @node_cluster.sequences.size,
          groups_names: @node_cluster.root_nodes.map(&:name).join,
          benchmarks: format_benchmarks,
          width: @source_bitmap.w,
          height: @processing_height,
          treemap: (@node_cluster.treemap if @options.has_key?(:treemap)),
          options: @ori_options,
          versus: @options[:versus],
          number_of_threads: 0
        }
        Result.new(@node_cluster.polygons, metadata)
      end

      def get_shapelines
        shapes = []
        @node_cluster.vert_nodes.each do |line|
          line.each do |node|
            shapes << {start_x: node.min_x, end_x: node.max_x, y: node.y}
          end
        end
        shapes
      end

      def draw_polygons(png_image)
        Contrek::Bitmaps::Painting.direct_draw_polygons(@node_cluster.polygons, png_image)
      end

      def draw_shapelines(png_image)
        slines = get_shapelines
        color = ChunkyPNG::Color("blue @ 1.0")
        slines.each do |sline|
          png_image.draw_line(sline[:start_x], sline[:y], sline[:end_x], sline[:y], color)
        end
      end

      def inspect
        ""
      end

      def start_x
        0
      end

      def end_x
        @source_bitmap.w
      end

      def transpose?
        false
      end

      private

      # image scan
      def scan
        offset = (@node_cluster.options[:connectivity] == 8) ? 1 : 0
        last_color = nil
        matching = false
        min_x = start_x
        max_x = start_x
        @source_bitmap.scan(start_x: start_x, end_x: end_x, end_y: @processing_height) do |x, y, color|
          # puts "#{x} #{y}"
          if @matcher.match?(color) && matching == false
            min_x = x
            last_color = color
            matching = true
            if x == (end_x - 1)
              max_x = x
              Contrek::Finder::Node.new(@node_cluster, min_x, max_x, y, last_color, offset)
              matching = false
            end
          elsif @matcher.unmatch?(color) && matching == true
            max_x = x - 1
            Contrek::Finder::Node.new(@node_cluster, min_x, max_x, y, last_color, offset)
            matching = false
          elsif x == (end_x - 1) && matching == true
            max_x = x
            Contrek::Finder::Node.new(@node_cluster, min_x, max_x, y, last_color, offset)
            matching = false
          end
        end
      end

      def multiclass_scan
        offset = (@node_cluster.options[:connectivity] == 8) ? 1 : 0
        current_color = nil
        min_x = start_x
        current_y = nil
        last_x = end_x - 1

        @source_bitmap.scan(start_x: start_x, end_x: end_x, end_y: @processing_height) do |x, y, color|
          if current_y != y || (current_color && color != current_color)
            unless current_color.nil?
              Contrek::Finder::Node.new(@node_cluster, min_x, ((current_y == y) ? x - 1 : last_x), current_y, current_color, offset, current_color.ord)
            end
            min_x = x if current_y == y
          end

          if current_y != y
            current_y = y
            min_x = x
          end

          current_color = color
          if x == last_x && current_color
            Contrek::Finder::Node.new(@node_cluster, min_x, last_x, current_y, current_color, offset, current_color.ord)
            current_color = nil
          end
        end
      end

      def format_benchmarks
        r = {}
        total = 0
        @reports.each do |k, v|
          r[k] = (v.real * 1000).round(3)
          total += v.real * 1000
        end
        r[:total] = total.round(3)
        r
      end
    end
  end
end
