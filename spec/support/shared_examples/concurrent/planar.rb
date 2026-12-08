# frozen_string_literal: true

RSpec.shared_examples "concurrent_planar" do
  describe "planar" do
    it "multitiles planar case 1" do
      chunk = "111111      " \
              "11111 1     " \
              "11111111    " \
              "11111111    " \
              "1 111111    " \
              "11 11111    " \
              "1111111     "

      result = @polygon_finder_class.new(
        bitmap: @bitmap_class.new(chunk, 12),
        matcher: @matcher,
        options: {topology: :planar, number_of_tiles: 2, versus: :a, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "multitiles planar case 2" do
      chunk = "   111111111" \
              "111    11111" \
              "111    11111" \
              "11       111" \
              "11       111" \
              "111111111111" \
              "111111111111"

      result = @polygon_finder_class.new(
        bitmap: @bitmap_class.new(chunk, 12),
        matcher: @matcher,
        options: {topology: :planar, number_of_tiles: 2, versus: :o, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "multitiles planar case 3" do
      chunk = " 111111111111111" \
              "1              1" \
              "1              1" \
              "1              1" \
              "1              1" \
              "1111111111111111"

      result = @polygon_finder_class.new(
        bitmap: @bitmap_class.new(chunk, 16),
        matcher: @matcher,
        options: {topology: :planar, number_of_tiles: 3, versus: :o, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "multitiles planar case 4" do
      chunk = "111111111111" \
              "1   11111111" \
              "1   11111111" \
              "1111   11111" \
              "1111   11111" \
              "1111111   11" \
              "1111111   11" \
              "111111111111"

      result = @polygon_finder_class.new(
        bitmap: @bitmap_class.new(chunk, 12),
        matcher: @matcher,
        options: {
          topology: :planar,
          number_of_tiles: 3,
          versus: :a,
          compress: {uniq: true, linear: true}
        }
      ).process_info
      expect(result.points).to match_expected_json

      result = @polygon_finder_class.new(
        bitmap: @bitmap_class.new(chunk, 12),
        matcher: @matcher,
        options: {
          topology: :planar,
          number_of_tiles: 3,
          versus: :o,
          compress: {uniq: true, linear: true}
        }
      ).process_info
      expect(result.points).to match_expected_json(addons: [:o])
    end

    it "multitiles planar case 5" do
      chunk = "111111111111" \
              "11  11111111" \
              "11   1111111" \
              "11   1111111" \
              "111  1111111" \
              "1111  111111" \
              "1111  111111" \
              "1111 1111111" \
              "1111 1111111" \
              "11111  11111" \
              "111111  1111" \
              "111111111111" \
              "111111111111" \

      result = @polygon_finder_class.new(
        bitmap: @bitmap_class.new(chunk, 12),
        matcher: @matcher,
        options: {topology: :planar, number_of_tiles: 2, versus: :o, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "multitiles planar case 6" do
      chunk = "111111111111" \
              "111111111111" \
              "11        11" \
              "11        11" \
              "11  11    11" \
              "11  1 11  11" \
              "11  11    11" \
              "11        11" \
              "11        11" \
              "111111111111" \
              "111111111111"

      result = @polygon_finder_class.new(
        bitmap: @bitmap_class.new(chunk, 12),
        matcher: @matcher,
        options: {topology: :planar, number_of_tiles: 2, versus: :o, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "multitiles planar case 7" do
      chunk = "111111111111" \
              "111111111111" \
              "11        11" \
              "11        11" \
              "11  11    11" \
              "11  1 111111" \
              "11  11    11" \
              "11        11" \
              "11        11" \
              "111111111111" \
              "111111111111"

      result = @polygon_finder_class.new(
        bitmap: @bitmap_class.new(chunk, 12),
        matcher: @matcher,
        options: {topology: :planar, number_of_tiles: 2, versus: :o, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "multitiles planar case 8" do
      chunk = "111111111111" \
              "111111111111" \
              "11   1    11" \
              "11   1    11" \
              "11  11    11" \
              "11  1 111111" \
              "11  11    11" \
              "11        11" \
              "11        11" \
              "111111111111" \
              "111111111111"

      result = @polygon_finder_class.new(
        bitmap: @bitmap_class.new(chunk, 12),
        matcher: @matcher,
        options: {topology: :planar, number_of_tiles: 2, versus: :o, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "multitiles planar case 9" do
      chunk = "111111111111" \
              "111111111111" \
              "11        11" \
              "11  11111111" \
              "11 11    111" \
              "11 1 1111111" \
              "11 11    111" \
              "11        11" \
              "11        11" \
              "111111111111" \
              "111111111111"

      result = @polygon_finder_class.new(
        bitmap: @bitmap_class.new(chunk, 12),
        matcher: @matcher,
        options: {topology: :planar, number_of_tiles: 2, versus: :o, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end
  end
end
