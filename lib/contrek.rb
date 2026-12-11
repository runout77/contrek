# frozen_string_literal: true

require "contrek/version"
require "contrek/bitmaps/painting"
require "contrek/bitmaps/rendering"
require "contrek/bitmaps/bitmap"
require "contrek/bitmaps/chunky_bitmap"
require "contrek/bitmaps/rgba_bitmap"
require "contrek/bitmaps/png_bitmap"
require "contrek/bitmaps/raw_bitmap"
require "contrek/bitmaps/rgb_color"
require "contrek/bitmaps/rgb_cpp_color"
require "contrek/bitmaps/sample_generator"
require "contrek/bitmaps/streaming/raster_streamer"
require "contrek/bitmaps/streaming/sources/base"
require "contrek/bitmaps/streaming/sources/ascii"
require "contrek/bitmaps/streaming/sources/png"
require "contrek/bitmaps/streaming/sources/tiff"
require "contrek/shared/result"
require "contrek/shared/opencv_converter"
require "contrek/finder/bounds"
require "contrek/finder/list"
require "contrek/finder/list_entry"
require "contrek/finder/listable"
require "contrek/finder/lists"
require "contrek/finder/node"
require "contrek/finder/node_cluster"
require "contrek/finder/concurrent/fake_cluster"
require "contrek/finder/polygon_finder"
require "contrek/finder/vertical_polygon_finder"
require "contrek/finder/result"
require "contrek/finder/concurrent/clipped_polygon_finder"
require "contrek/finder/concurrent/hub"
require "contrek/finder/concurrent/end_point"
require "contrek/finder/concurrent/queueable"
require "contrek/finder/concurrent/part"
require "contrek/finder/concurrent/partitionable"
require "contrek/finder/concurrent/listable"
require "contrek/finder/concurrent/poolable"
require "contrek/finder/concurrent/position"
require "contrek/finder/concurrent/sequence"
require "contrek/finder/concurrent/sequence_exverting"
require "contrek/finder/concurrent/shape"
require "contrek/finder/concurrent/tile"
require "contrek/finder/concurrent/inner_polyline"
require "contrek/finder/concurrent/polyline"
require "contrek/finder/concurrent/cluster"
require "contrek/finder/concurrent/finder"
require "contrek/finder/concurrent/merger"
require "contrek/finder/concurrent/merger_validator"
require "contrek/finder/concurrent/horizontal_merger"
require "contrek/finder/concurrent/vertical_merger"
require "contrek/finder/concurrent/streaming_merger"
require "contrek/finder/concurrent/callback_streaming_merger"
require "contrek/finder/concurrent/svg_streaming_merger"
require "contrek/finder/concurrent/geo_json_streaming_merger"
require "contrek/finder/concurrent/cursor"
require "contrek/matchers/matcher"
require "contrek/matchers/matcher_hsb"
require "contrek/matchers/value_not_matcher"
require "contrek/reducers/reducer"
require "contrek/reducers/linear_reducer"
require "contrek/reducers/uniq_reducer"
require "contrek/reducers/visvalingam_reducer"
require "contrek/reducers/douglas_peucker_reducer"
require "contrek/reducers/raster_reducer"
require "cpp_polygon_finder"
require "contrek/cpp/cpp_concurrent_finder"
require "contrek/cpp/cpp_concurrent_merger"
require "contrek/cpp/cpp_concurrent_horizontal_merger"
require "contrek/cpp/cpp_concurrent_vertical_merger"
require "contrek/cpp/cpp_svg_concurrent_streaming_merger"
require "contrek/cpp/cpp_geo_json_concurrent_streaming_merger"
require "contrek/cpp/cpp_callback_concurrent_streaming_merger"
require "contrek/cpp/cpp_tempfile"
require "contrek/cpp/cpp_result"

module Contrek
  class << self
    def contour!(png_file_path:, options: {})
      default_options = {native: true, class: "value_not_matcher", color: {r: 0, g: 0, b: 0, a: 255}}.merge(options)
      default_options[:native] ? compute_cpp(png_file_path, default_options) : compute_ruby_pure(png_file_path, default_options)
    end

    private

    def compute_cpp(png_file_path, options)
      color = Bitmaps::RgbCppColor.new(**options[:color])
      png_bitmap = CPPPngBitMap.new(png_file_path)
      rgb_matcher_klass = (options[:class] == "value_not_matcher") ? CPPRGBNotMatcher : CPPRGBMatcher
      rgb_matcher = rgb_matcher_klass.new(color.raw)
      if options.key?(:number_of_threads) || options[:finder]&.key?(:number_of_tiles)
        Contrek::Cpp::CPPConcurrentFinder.new(
          number_of_threads: options.dig(:number_of_threads) || 0,
          bitmap: png_bitmap,
          matcher: rgb_matcher,
          options: {versus: :a}.merge(options[:finder] || {})
        ).process_info
      else
        CPPPolygonFinder.new(png_bitmap,
          rgb_matcher,
          nil,
          {versus: :a}.merge(options[:finder] || {})).process_info
      end
    end

    def compute_ruby_pure(png_file_path, options)
      color = Bitmaps::RgbCppColor.new(**options[:color])
      png_bitmap = Bitmaps::PngBitmap.new(png_file_path)
      rgb_matcher = const_get("Contrek::Matchers::" + camelize("value_not_matcher")).new(color.raw)
      if options.key?(:number_of_threads) || options[:finder]&.key?(:number_of_tiles)
        Contrek::Concurrent::Finder.new(
          number_of_threads: options.key?(:threads),
          bitmap: png_bitmap,
          matcher: rgb_matcher,
          options: {versus: :a}.merge(options[:finder] || {})
        ).process_info
      else
        Contrek::Finder::PolygonFinder.new(png_bitmap,
          rgb_matcher,
          nil,
          {versus: :a}.merge(options[:finder] || {})).process_info
      end
    end

    def camelize(str)
      str.split("_").map { |e| e.capitalize }.join
    end
  end
end
