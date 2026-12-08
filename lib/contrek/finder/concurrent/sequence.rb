# frozen_string_literal: true

module Contrek
  module Concurrent
    class Sequence
      attr_accessor :shape
      prepend Queueable

      def inner_sequences
        []
      end

      def inject_exverted_points!(exverted_points)
      end

      def residual_exverted_points
      end

      def finalize!
        to_a
      end
    end
  end
end
