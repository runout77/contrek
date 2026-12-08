# frozen_string_literal: true

RSpec.shared_examples "planar" do
  describe "planar" do
    it "case 1" do
      chunk = "1111111111111111" \
              "22222222    3333" \
              "44444   5   6666" \
              "777777 88   9999" \
              "0000000000000000"

      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 16),
        @matcher,
        nil,
        {named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.metadata[:groups]).to eq(1)
      expect(result.points).to match_expected_json(addons: [:default])

      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 16),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.metadata[:groups]).to eq(1)
      expect(result.points).to match_expected_json
    end

    it "case 2" do
      chunk = "1111111111" \
              "222 3 4444" \
              "5555 66666" \
              "777 8 9999" \
              "0000000000"
      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 10),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.metadata[:groups]).to eq(1)
      expect(result.points).to match_expected_json
    end

    it "case 3" do
      chunk = "1111111111111111" \
              "111 111 111 1111" \
              "1111 1  11 11111" \
              "111 111 111 1111" \
              "1111111111111111"
      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 16),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.metadata[:groups]).to eq(1)
      expect(result.points).to match_expected_json
    end

    it "case 4" do
      chunk = "11111111111111111111" \
              "11 11111111111111111" \
              "111 1111111111111111" \
              "1111 111111111111111" \
              "11111 11111111111111" \
              "111111 1111111111111" \
              "1111111 111111111111" \
              "11111111111111111111"
      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 20),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.metadata[:groups]).to eq(1)
      expect(result.points).to match_expected_json
    end

    it "case 5" do
      chunk = "1111111111111111" \
              "1111111111111111" \
              "11 1111111111111" \
              "111       111111" \
              "111       111111" \
              "111   11  111111" \
              "111   11  111111" \
              "111       111111" \
              "111       111111" \
              "1111111111 11111" \
              "1111111111111111"
      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 16),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.metadata[:groups]).to eq(2)
      expect(result.points).to match_expected_json
    end

    it "case 6" do
      chunk = "11111111111111" \
              "22 33    55 66" \
              "111        111" \
              "11 11    11 11" \
              "11111111111111"
      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 14),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.metadata[:groups]).to eq(1)
      expect(result.points).to match_expected_json
    end

    it "case 7" do
      chunk = "111111111111" \
              "111111  1111" \
              "111111  1111" \
              "11111   1111" \
              "1111 1111111" \
              "111111111111"
      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 12),
        @matcher,
        nil,
        {multiclass: true, topology: :planar, named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.metadata[:groups]).to eq(3)
      expect(result.points).to match_expected_json
    end

    it "case 8" do
      chunk = "    111   " \
              "    222   " \
              "   3      "
      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 10),
        @matcher,
        nil,
        {versus: :o, topology: :planar, named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.metadata[:groups]).to eq(2)
      expect(result.points).to match_expected_json
    end

    it "case 9" do
      chunk = "            " \
              "      11    " \
              "     222    " \
              "    3       " \
              "            "
      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 12),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "case 10" do
      chunk = "      1     " \
              "      2     " \
              "     3 4    " \
              "       5    " \
              "            "
      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 12),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "case 11" do
      chunk = "  1111    " \
              "  2 3     " \
              "  44      "

      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 10),
        @matcher,
        nil,
        {named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json

      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 10),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json(addons: [:planar])

      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 10),
        @matcher,
        nil,
        {topology: :planar, versus: :o, named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json(addons: [:planar, :o])
    end

    it "case 12" do
      chunk = "111111" \
              "1   11" \
              "1 11 1" \
              "11   1" \
              "111111"

      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 6),
        @matcher,
        nil,
        {named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json

      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 6),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json

      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 6),
        @matcher,
        nil,
        {topology: :planar, versus: :o, named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json(addons: [:planar, :o])
    end

    it "case 13" do
      chunk = "111111" \
              "1    1" \
              "1 1  1" \
              "11  11" \
              "111111"

      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 6),
        @matcher,
        nil,
        {named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json

      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 6),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "case 14" do
      chunk = "11111111" \
              "222 3333" \
              "44 55555" \
              "66666666"
      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 8),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.metadata[:groups]).to eq(1)
      expect(result.points).to match_expected_json
    end

    it "case 15" do
      chunk = "11111111" \
              "2222 333" \
              "444 5555" \
              "66 77777" \
              "88888888"
      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 8),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.metadata[:groups]).to eq(1)
      expect(result.points).to match_expected_json
    end

    it "case 16" do
      chunk = "11111111" \
              "2222 333" \
              "444 5555" \
              "66 77777" \
              "88888888"
      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 8),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true, versus: :o, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.metadata[:groups]).to eq(1)
      expect(result.points).to match_expected_json
    end

    it "case 17" do
      chunk = "1111111111" \
              "222 3 4444" \
              "5555 66666" \
              "7777777777"
      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 10),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true, versus: :o, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.metadata[:groups]).to eq(1)
      expect(result.points).to match_expected_json
    end

    it "case 18" do
      chunk = "1111111111" \
              "222 3 4444" \
              "5555 66666" \
              "7777777777"
      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 10),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.metadata[:groups]).to eq(1)
      expect(result.points).to match_expected_json
    end

    it "case 19" do
      chunk = "11111111  " \
              "2      3  " \
              "4 B A  6  " \
              "7    88   " \
              "9999999   "

      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 10),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "case 20" do
      chunk = "11111111  " \
              "2      3  " \
              "2 666  3  " \
              "4 6 7 6   " \
              "7 66 8    " \
              "7    8    " \
              "9999999   "

      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 10),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "case 21" do
      chunk = "11111111111111" \
              "1            1" \
              "1  22222     1" \
              "1  2   2     1" \
              "1  2 3 2     1" \
              "1  22 22     1" \
              "1     4      1" \
              "1    5 6     1" \
              "1   7   8    1" \
              "1111 111 11111" \
              "11111111111111"

      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 14),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true, bounds: true, compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "case 22" do
      chunk = "1111111111111111" \
              "111 1111111 1111" \
              "1111 11111 11111" \
              "11111 111 111111" \
              "111111   1111111" \
              "11111 111 111111" \
              "1111 11111 11111" \
              "111 1111111 1111" \
              "1111111111111111"

      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 16),
        @matcher,
        nil,
        {topology: :planar,
         named_sequences: true,
         bounds: true,
         compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "case 23" do
      chunk = "111111" \
              "1    1" \
              "1 11 1" \
              "11  11" \
              "111111"

      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 6),
        @matcher,
        nil,
        {topology: :planar,
         named_sequences: true,
         bounds: true,
         compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "case 24" do
      chunk = "1111111111111111" \
              "1              1" \
              "1 22222222222  1" \
              "1 2         2  1" \
              "1 2 33333   2  1" \
              "1 2 3   3   2  1" \
              "1 2 3 4 3   2  1" \
              "1 2 33 33   2  1" \
              "1 2   5     2  1" \
              "1 2222 222222  1" \
              "1     6        1" \
              "1    7 8       1" \
              "11111 1 11111111" \
              "1111111111111111"

      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 16),
        @matcher,
        nil,
        {
          topology: :planar,
          named_sequences: true,
          bounds: true,
          compress: {uniq: true, linear: true}
        }
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "case 25" do
      chunk = "         " \
              "  2222   " \
              " 22222   " \
              " 2 22222 " \
              "  22222  " \
              "  2222   " \
              "    2    " \
              "         "

      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 9),
        @matcher,
        nil,
        {topology: :planar,
         named_sequences: true,
         bounds: true,
         compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "case 26" do
      chunk = "111111111111" \
              "2 333  44444" \
              "5555 66 7777" \
              "8 9999 AA BB" \
              "CCCCCCCCCCCC"
      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 12),
        @matcher,
        nil,
        {topology: :planar,
         named_sequences: true,
         bounds: true,
         compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "case 27" do
      chunk = "1111   222222222" \
              "   33333333   44" \
              "5 6666666 777777" \
              "88888888 9999999" \
              "0000000000000000"

      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 16),
        @matcher,
        nil,
        {topology: :planar,
         named_sequences: true,
         bounds: true,
         compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "case 28" do
      chunk = " 11  444  77" \
              "2 2 5  5 8 8" \
              "333 6666 999"
      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 12),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true,
         return_exverted_points: true,
         compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "case 29" do
      chunk = "     11" \
              "   22  " \
              "       " \
              "33     " \
              "  44   " \
              "       " \
              " 55    " \
              "   66  "
      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 7),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true,
         return_exverted_points: true,
         compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "case 30" do
      chunk = "     11" \
              "     11" \
              "   22  " \
              "       " \
              "33     " \
              "33     " \
              "  44   " \
              "       " \
              " 55    " \
              " 55    " \
              "   66  "
      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 7),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true,
         return_exverted_points: true,
         compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end

    it "case 31" do
      chunk = "     11" \
              "   22  " \
              "   22  " \
              "       " \
              "33     " \
              "  44   " \
              "  44   " \
              "       " \
              " 55    " \
              "   66  " \
              "   66  "
      result = @polygon_finder_class.new(
        @bitmap_class.new(chunk, 7),
        @matcher,
        nil,
        {topology: :planar, named_sequences: true,
         return_exverted_points: true,
         compress: {uniq: true, linear: true}}
      ).process_info
      expect(result.points).to match_expected_json
    end
  end
end
