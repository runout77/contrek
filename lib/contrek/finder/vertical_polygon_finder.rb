# frozen_string_literal: true

module Contrek
  module Finder
    class VerticalPolygonFinder < PolygonFinder
      def transpose?
        true
      end
    end
  end
end
