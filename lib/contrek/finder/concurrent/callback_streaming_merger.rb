# frozen_string_literal: true

module Contrek
  module Concurrent
    class CallbackStreamingMerger < StreamingMerger
      def initialize(callback:, options: {})
        raise ArgumentError, "Invalid callback" unless callback.respond_to?(:call)

        @callback = callback
        super(stream_to: nil, options: options)
      end

      private

      def stream_raw_polygons(polygons)
        @callback.call(polygons) unless polygons.empty?
      end

      def ensure_header
      end

      def ensure_footer
      end
    end
  end
end
