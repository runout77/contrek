# frozen_string_literal: true

module Contrek
  module Cpp
    class CPPCallbackConcurrentStreamingMerger < CPPCallbackStreamingMerger
      def self.new(callback:, number_of_threads: 0, options: nil)
        super(number_of_threads, options, callback)
      end
    end
  end
end
