/*
 * cpp_polygon_finder.cpp
 *
 *  Created on: 25 apr 2025
 *      Author: ema
 *      Copyright 2025 Emanuele Cesaroni
 */

#ifdef HAVE_TCMALLOC
#include <gperftools/malloc_extension.h>
#endif
#include <iostream>
#include <cstdint>
#include <list>
#include <vector>
#include <map>
#include <string>
#include <rice/rice.hpp>
#include <rice/stl.hpp>

#include "PolygonFinder/src/polygon/finder/PolygonFinder.h"
#include "PolygonFinder/src/polygon/finder/PolygonFinder.cpp"
#include "PolygonFinder/src/polygon/finder/VerticalPolygonFinder.h"
#include "PolygonFinder/src/polygon/finder/NodeCluster.cpp"
#include "PolygonFinder/src/polygon/finder/NodeCluster.h"
#include "PolygonFinder/src/polygon/finder/Node.cpp"
#include "PolygonFinder/src/polygon/finder/Node.h"
#include "PolygonFinder/src/polygon/finder/List.cpp"
#include "PolygonFinder/src/polygon/finder/List.h"
#include "PolygonFinder/src/polygon/finder/Lists.cpp"
#include "PolygonFinder/src/polygon/finder/Lists.h"
#include "PolygonFinder/src/polygon/finder/Polygon.h"
#include "PolygonFinder/src/polygon/bitmaps/Bitmap.h"
#include "PolygonFinder/src/polygon/bitmaps/Bitmap.cpp"
#include "PolygonFinder/src/polygon/bitmaps/RawBitmap.h"
#include "PolygonFinder/src/polygon/bitmaps/RawBitmap.cpp"
#include "PolygonFinder/src/polygon/bitmaps/FastPngBitmap.h"
#include "PolygonFinder/src/polygon/bitmaps/FastPngBitmap.cpp"
#include "PolygonFinder/src/polygon/bitmaps/RemoteFastPngBitmap.h"
#include "PolygonFinder/src/polygon/bitmaps/RemoteFastPngBitmap.cpp"
#include "PolygonFinder/src/polygon/bitmaps/streaming/RasterSource.h"
#include "PolygonFinder/src/polygon/bitmaps/streaming/AsciiSource.h"
#include "PolygonFinder/src/polygon/bitmaps/streaming/AsciiSource.cpp"
#ifdef CONTREK_HAS_TIFF
#include "PolygonFinder/src/polygon/bitmaps/streaming/TiffSource.h"
#include "PolygonFinder/src/polygon/bitmaps/streaming/TiffSource.cpp"
#endif
#include "PolygonFinder/src/polygon/bitmaps/streaming/PngSource.h"
#include "PolygonFinder/src/polygon/bitmaps/streaming/PngSource.cpp"
#include "PolygonFinder/src/polygon/bitmaps/streaming/RasterStreamer.h"
#include "PolygonFinder/src/polygon/matchers/Matcher.h"
#include "PolygonFinder/src/polygon/matchers/Matcher.cpp"
#include "PolygonFinder/src/polygon/matchers/ValueNotMatcher.h"
#include "PolygonFinder/src/polygon/matchers/ValueNotMatcher.cpp"
#include "PolygonFinder/src/polygon/matchers/RGBMatcher.h"
#include "PolygonFinder/src/polygon/matchers/RGBMatcher.cpp"
#include "PolygonFinder/src/polygon/matchers/RGBNotMatcher.h"
#include "PolygonFinder/src/polygon/matchers/RGBNotMatcher.cpp"
#include "PolygonFinder/src/polygon/reducers/Reducer.cpp"
#include "PolygonFinder/src/polygon/reducers/Reducer.h"
#include "PolygonFinder/src/polygon/reducers/UniqReducer.cpp"
#include "PolygonFinder/src/polygon/reducers/UniqReducer.h"
#include "PolygonFinder/src/polygon/reducers/LinearReducer.cpp"
#include "PolygonFinder/src/polygon/reducers/LinearReducer.h"
#include "PolygonFinder/src/polygon/reducers/VisvalingamReducer.cpp"
#include "PolygonFinder/src/polygon/reducers/VisvalingamReducer.h"
#include "PolygonFinder/src/polygon/reducers/RasterReducer.cpp"
#include "PolygonFinder/src/polygon/reducers/RasterReducer.h"
#include "PolygonFinder/src/polygon/reducers/DouglasPeuckerReducer.cpp"
#include "PolygonFinder/src/polygon/reducers/DouglasPeuckerReducer.h"
#include "PolygonFinder/src/polygon/finder/concurrent/Finder.h"
#include "PolygonFinder/src/polygon/finder/concurrent/Finder.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/Poolable.h"
#include "PolygonFinder/src/polygon/finder/concurrent/Poolable.cpp"
#include "PolygonFinder/src/polygon/finder/FinderUtils.h"
#include "PolygonFinder/src/polygon/finder/Options.h"
#include "PolygonFinder/src/polygon/finder/FinderUtils.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/ClippedPolygonFinder.h"
#include "PolygonFinder/src/polygon/finder/concurrent/ClippedPolygonFinder.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/Tile.h"
#include "PolygonFinder/src/polygon/finder/concurrent/Tile.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/Polyline.h"
#include "PolygonFinder/src/polygon/finder/concurrent/Polyline.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/InnerPolyline.h"
#include "PolygonFinder/src/polygon/finder/concurrent/InnerPolyline.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/Partitionable.h"
#include "PolygonFinder/src/polygon/finder/concurrent/Partitionable.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/Shape.h"
#include "PolygonFinder/src/polygon/finder/concurrent/Shape.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/FakeCluster.h"
#include "PolygonFinder/src/polygon/finder/concurrent/FakeCluster.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/Cluster.h"
#include "PolygonFinder/src/polygon/finder/concurrent/Cluster.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/Hub.h"
#include "PolygonFinder/src/polygon/finder/concurrent/Hub.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/Part.h"
#include "PolygonFinder/src/polygon/finder/concurrent/Part.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/Position.h"
#include "PolygonFinder/src/polygon/finder/concurrent/Position.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/EndPoint.h"
#include "PolygonFinder/src/polygon/finder/concurrent/EndPoint.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/Cursor.h"
#include "PolygonFinder/src/polygon/finder/concurrent/Cursor.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/Sequence.h"
#include "PolygonFinder/src/polygon/finder/concurrent/Sequence.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/PartPool.h"
#include "PolygonFinder/src/polygon/finder/concurrent/PartPool.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/Merger.h"
#include "PolygonFinder/src/polygon/finder/concurrent/Merger.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/MergerValidator.h"
#include "PolygonFinder/src/polygon/finder/concurrent/MergerValidator.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/HorizontalMerger.h"
#include "PolygonFinder/src/polygon/finder/concurrent/HorizontalMerger.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/VerticalMerger.h"
#include "PolygonFinder/src/polygon/finder/concurrent/VerticalMerger.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/StreamingMerger.h"
#include "PolygonFinder/src/polygon/finder/concurrent/StreamingMerger.cpp"
#include "PolygonFinder/src/polygon/finder/concurrent/SvgStreamingMerger.h"
#include "PolygonFinder/src/polygon/finder/concurrent/GeoJsonStreamingMerger.h"
#include "PolygonFinder/src/polygon/finder/concurrent/CallbackStreamingMerger.h"
#include "PolygonFinder/src/polygon/finder/concurrent/ShapePool.h"
#include "PolygonFinder/src/polygon/finder/concurrent/ShapePool.cpp"
extern "C" {
  #include "PolygonFinder/src/polygon/bitmaps/spng.h"
}

class RubyResult {
 public:
  Rice::Array polygons;
  Rice::Hash metadata;
};

using namespace Rice;

namespace Rice::detail {

template<>
class From_Ruby<Options>
{ public:
  Convertible is_convertible(VALUE value)
  { switch (rb_type(value))
    { case RUBY_T_HASH:
      case RUBY_T_NIL:
        return Convertible::Cast;
        break;
      default:
        return Convertible::None;
    }
  }
  Options convert(VALUE value)
  { Options options;
    if (rb_type(value) == RUBY_T_NIL) return(options);
    Rice::Hash hash = (Rice::Hash) value;
    for (Rice::Hash::iterator it = hash.begin(); it != hash.end(); ++it) {
      Rice::String keyString = it->key.to_s();
      Rice::Object value = it->value;
      switch (value.rb_type()) {
        case T_STRING:
          options[keyString.str()] = ((Rice::String) value).str();
          break;
        case T_SYMBOL:
          options[keyString.str()] = ::Identifier(((Rice::Symbol) value).str());
          break;
        case T_FLOAT:
          options[keyString.str()] = NUM2DBL(value.value());
          break;
        case T_FIXNUM:
        case T_BIGNUM:
          options[keyString.str()] = static_cast<std::int64_t>(NUM2LL(value.value()));
          break;
        case T_TRUE:
          options[keyString.str()] = true;
          break;
        case T_FALSE:
          options[keyString.str()] = false;
          break;
        case T_HASH:
          options[keyString.str()] = From_Ruby<Options>().convert(value.value());
          break;
        case T_NIL:
          options[keyString.str()] = OptionValue();
          break;
        default:
          rb_raise(rb_eTypeError,
                   "Unsupported option value type for '%s': %s",
                   keyString.str().c_str(),
                   rb_obj_classname(value.value()));
          break;
       }
    }
    return options;
  }
};

Rice::Object option_value_to_ruby(const OptionValue& option_value);
Rice::Hash options_to_ruby(const Options& options) {
  Rice::Hash hash;
  for (const auto& [key, value] : options.values()) {
    hash[Rice::Symbol(key)] = option_value_to_ruby(value);
  }
  return hash;
}

Rice::Object option_value_to_ruby(const OptionValue& option_value) {
  if (option_value.is_bool()) {
    return Rice::Object(option_value.as_bool() ? Qtrue : Qfalse);
  }
  if (option_value.is_integer()) {
    return Rice::Object(LL2NUM(option_value.as_integer()));
  }
  if (option_value.is_double()) {
    return Rice::Object(DBL2NUM(option_value.as_double()));
  }
  if (option_value.is_string()) {
    return Rice::String(option_value.as_string());
  }
  if (option_value.is_identifier()) {
    return Rice::Symbol(option_value.as_identifier().value);
  }
  if (option_value.is_options()) {
    return options_to_ruby(option_value.as_options());
  }
  return Rice::Object(Qnil);
}

Rice::Array points_to_ruby(const std::vector<Point>& points) {
  Rice::Array result;
  for (const Point& p : points) {
    result.push(p.x);
    result.push(p.y);
  }
  return result;
}

Rice::Hash polygon_to_ruby(const Polygon& polygon,bool inject_bounds,bool multiclass) {
  Rice::Hash poly_hash;
  poly_hash[Symbol("outer")] = points_to_ruby(polygon.outer);
  Rice::Array inner_collection;
  for (const auto& sequence : polygon.inner) {
    inner_collection.push(points_to_ruby(sequence));
  }
  poly_hash[Symbol("inner")] = inner_collection;
  if (polygon.exverted_points.has_value()) {
    poly_hash[Symbol("exverted_points")] =
      points_to_ruby(*polygon.exverted_points);
  }
  if (inject_bounds) {
    Rice::Hash bounds_hash;
    bounds_hash[Symbol("min_x")] = polygon.bounds.min_x;
    bounds_hash[Symbol("max_x")] = polygon.bounds.max_x;
    bounds_hash[Symbol("min_y")] = polygon.bounds.min_y;
    bounds_hash[Symbol("max_y")] = polygon.bounds.max_y;
    poly_hash[Symbol("bounds")] = bounds_hash;
  }
  if (multiclass) {
    poly_hash[Symbol("class")] = polygon.class_id;
  }
  return poly_hash;
}

template<>
class To_Ruby<ProcessResult*>
{public:
  VALUE convert(ProcessResult* const & pr)
  { if (!pr) {
      return Qnil;
    }
    RubyResult* rr = new RubyResult();
    Rice::Data_Object<RubyResult> rb_result(rr);
    bool inject_bounds = pr->has_bounds;

    Rice::Hash return_me = Rice::Hash();
    Rice::Hash benchmarks_rb;
    for (auto const& [name, value] : pr->benchmarks) {
      benchmarks_rb[Rice::String(name)] = value;
    }
    return_me[Symbol("benchmarks")] = benchmarks_rb;
    return_me[Symbol("groups")] = pr->groups;
    return_me[Symbol("named_sequence")] = pr->named_sequence;
    return_me[Symbol("width")] = pr->width;
    return_me[Symbol("height")] = pr->height;
    return_me[Symbol("versus")] = Symbol(pr->versus == Node::O ? "o" : "a");
    return_me[Symbol("options")] = options_to_ruby(pr->options);
    return_me[Symbol("number_of_threads")] = pr->number_of_threads;

    Rice::Array out;
    for (const Polygon& polygon : pr->polygons) {
      out.push(polygon_to_ruby(
        polygon,
        inject_bounds,
        pr->options.contains("multiclass")
      ));
    }
    rr->polygons = out;

    // Treemap
    Rice::Array tmapout;
    for (const auto& tm : pr->treemap) {
      Rice::Array tmentry;
      tmentry.push(tm.first);
      tmentry.push(tm.second);
      tmapout.push(tmentry);
    }
    return_me[Symbol("treemap")] = tmapout;
    rr->metadata = return_me;

    // Protects objects 'out' and 'return_me' linking them to the ruby instance preventing GC
    // garbage collector to free them before the instance itself.
    Rice::Object ruby_obj = rb_result;
    ruby_obj.iv_set("@polygons_storage", out);
    ruby_obj.iv_set("@metadata_storage", return_me);

    delete pr;
    return rb_result.value();
  }
};

// converts back ProcessResult
ProcessResult ruby_result_to_process_result(Rice::Object rb_result) {
  ProcessResult pr;

  Rice::Hash metadata = rb_result.iv_get("@metadata_storage");
  pr.width = detail::From_Ruby<int>().convert(metadata[Symbol("width")].value());
  pr.height = detail::From_Ruby<int>().convert(metadata[Symbol("height")].value());
  pr.versus = metadata[Symbol("versus")] == Symbol("o") ? Node::O : Node::A;
  pr.options = detail::From_Ruby<Options>().convert(metadata[Symbol("options")].value());

  Rice::Array rb_polygons = rb_result.iv_get("@polygons_storage");
  for (size_t i = 0; i < rb_polygons.size(); ++i) {
    Rice::Hash rb_poly = (Rice::Hash)rb_polygons[i];
    Polygon poly;
    Rice::Object rb_class = rb_poly[Symbol("class")];
    if (!rb_class.is_nil()) {
      poly.class_id = detail::From_Ruby<unsigned int>().convert(rb_class.value());
    }
    // BOUNDS
    Rice::Object rb_bounds_obj = rb_poly[Symbol("bounds")];
    if (!rb_bounds_obj.is_nil()) {
        Rice::Hash rb_bounds = (Rice::Hash)rb_bounds_obj;
        poly.bounds.min_x = detail::From_Ruby<int>().convert(rb_bounds[Symbol("min_x")].value());
        poly.bounds.max_x = detail::From_Ruby<int>().convert(rb_bounds[Symbol("max_x")].value());
        poly.bounds.min_y = detail::From_Ruby<int>().convert(rb_bounds[Symbol("min_y")].value());
        poly.bounds.max_y = detail::From_Ruby<int>().convert(rb_bounds[Symbol("max_y")].value());
    }
    // OUTER
    Rice::Array outer_flat = (Rice::Array)rb_poly[Symbol("outer")];
    for (size_t j = 0; j < outer_flat.size(); j += 2) {
      int px = detail::From_Ruby<int>().convert(outer_flat[j].value());
      int py = detail::From_Ruby<int>().convert(outer_flat[j+1].value());
      poly.outer.push_back(Point(px, py));
    }
    // INNER
    Rice::Array inner_collection = (Rice::Array)rb_poly[Symbol("inner")];
    for (size_t j = 0; j < inner_collection.size(); ++j) {
      Rice::Array sequence_flat = (Rice::Array)inner_collection[j];
      std::vector<Point> hole;
      for (size_t k = 0; k < sequence_flat.size(); k += 2) {
        int px = detail::From_Ruby<int>().convert(sequence_flat[k].value());
        int py = detail::From_Ruby<int>().convert(sequence_flat[k+1].value());
        hole.push_back(Point(px, py));
      }
      poly.inner.push_back(hole);
    }
    // EXVERTED POINTS
    Rice::Object rb_exverted = rb_poly[Symbol("exverted_points")];
    if (!rb_exverted.is_nil()) {
      Rice::Array exverted_flat = (Rice::Array)rb_exverted;
      auto& points = poly.exverted_points.emplace();
      for (size_t j = 0; j < exverted_flat.size(); j += 2) {
        int px = detail::From_Ruby<int>().convert(exverted_flat[j].value());
        int py = detail::From_Ruby<int>().convert(exverted_flat[j+1].value());
        points.emplace_back(px, py);
      }
    }
    pr.polygons.push_back(poly);
  }
  return pr;
}

}  // namespace Rice::detail

struct OfstreamWrapper {
  std::string path;
  std::ofstream stream;
  OfstreamWrapper(std::string p) : path(p), stream(p, std::ios::out) {}
  void close() { stream.close(); }
  bool closed() { return !stream.is_open(); }
  void rewind() { /* noop */ }
  std::string read() {
    stream.flush();
    std::ifstream in(path);
    return std::string((std::istreambuf_iterator<char>(in)),
                        std::istreambuf_iterator<char>());
  }
  std::ofstream& get_stream() { return stream; }
};

SvgStreamingMerger* create_svg_streaming_merger(Object self,
                                         int number_of_threads,
                                         Options options,
                                         Object stream_obj,
                                         int total_width,
                                         int total_height) {
  OfstreamWrapper* wrapper = Rice::detail::From_Ruby<OfstreamWrapper*>().convert(stream_obj.value());
  return new SvgStreamingMerger(number_of_threads, options, &wrapper->get_stream(), total_width, total_height);
}

GeoJsonStreamingMerger* create_geo_json_streaming_merger(Object self,
                                         int number_of_threads,
                                         Options options,
                                         Object stream_obj) {
  OfstreamWrapper* wrapper = Rice::detail::From_Ruby<OfstreamWrapper*>().convert(stream_obj.value());
  return new GeoJsonStreamingMerger(number_of_threads, options, &wrapper->get_stream());
}

CallbackStreamingMerger* create_callback_streaming_merger(
    Object self,
    int number_of_threads,
    Options options,
    Object callback) {

  if (!rb_respond_to(callback.value(), rb_intern("call"))) {
    throw std::invalid_argument("Invalid callback.");
  }

  auto callback_ref = std::shared_ptr<VALUE>(
    new VALUE(callback.value()),
    [](VALUE* value) {
      rb_gc_unregister_address(value);
      delete value;
    }
  );

  rb_gc_register_address(callback_ref.get());

  return new CallbackStreamingMerger(
    number_of_threads,
    options,
    [callback_ref](const std::list<Polygon>& polygons) {
      Rice::Object rb_callback(*callback_ref);
      Rice::Array result;

      for (const Polygon& polygon : polygons) {
        result.push(
          Rice::detail::polygon_to_ruby(polygon, false, true)
        );
      }

      rb_callback.call("call", result);
    }
  );
}

OfstreamWrapper* create_ofstream(Object self, std::string path) {
  return new OfstreamWrapper(path);
}

extern "C"
void Init_cpp_polygon_finder() {
  #ifdef HAVE_TCMALLOC
  MallocExtension::instance()->SetNumericProperty(
    "tcmalloc.max_total_thread_cache_bytes",
    1024 * 1024 * 1024);
  #endif

  Data_Type<Bitmap> rb_cBitmap =
    define_class<Bitmap>("CPPBitMap")
    .define_constructor(Constructor<Bitmap, std::string, int>())
    .define_method("value_set", &Bitmap::value_set)
    .define_method("value_at", &Bitmap::value_at)
    .define_method("w", &Bitmap::w)
    .define_method("h", &Bitmap::h)
    .define_method("get_bytes_per_pixel", &Bitmap::get_bytes_per_pixel)
    .define_method("error", &Bitmap::error)
    .define_method("clear", &Bitmap::clear)
    .define_method("print", &Bitmap::print);

  Data_Type<RawBitmap> rb_cRawBitmap =
    define_class<RawBitmap, Bitmap>("CPPRawBitMap")
    .define_constructor(Constructor<RawBitmap>())
    .define_constructor(Constructor<RawBitmap, uint, uint>())
    .define_method("rgb_value_at", &RawBitmap::rgb_value_at)
    .define_method("w", &RawBitmap::w)
    .define_method("h", &RawBitmap::h)
    .define_method("define", &RawBitmap::define)
    .define_method("draw_pixel", &RawBitmap::draw_pixel);

  Data_Type<RemoteFastPngBitmap> rb_cRemotePngBitmap =
    define_class<RemoteFastPngBitmap, Bitmap>("CPPRemotePngBitMap")
    .define_constructor(Constructor<RemoteFastPngBitmap, std::string*>(), Arg("url"))
    .define_method("value_set", &FastPngBitmap::value_set)
    .define_method("value_at", &FastPngBitmap::value_at)
    .define_method("rgb_value_at", &FastPngBitmap::rgb_value_at)
    .define_method("w", &FastPngBitmap::w)
    .define_method("h", &FastPngBitmap::h)
    .define_method("error", &FastPngBitmap::error)
    .define_method("print", &FastPngBitmap::print);

  Data_Type<FastPngBitmap> rb_cPngBitmap =
    define_class<FastPngBitmap, Bitmap>("CPPPngBitMap")
    .define_constructor(Constructor<FastPngBitmap, std::string>(), Arg("filename"))
    .define_method("value_set", &FastPngBitmap::value_set)
    .define_method("value_at", &FastPngBitmap::value_at)
    .define_method("rgb_value_at", &FastPngBitmap::rgb_value_at)
    .define_method("w", &FastPngBitmap::w)
    .define_method("h", &FastPngBitmap::h)
    .define_method("error", &FastPngBitmap::error)
    .define_method("print", &FastPngBitmap::print);

  Data_Type<RasterSource> rb_cRasterSource =
    define_class<RasterSource>("CPPRasterSource");

  Data_Type<AsciiSource> rb_cAsciiSource =
    define_class<AsciiSource, RasterSource>("CPPAsciiSource")
    .define_constructor(Constructor<AsciiSource, Bitmap&>(),Arg("bitmap"))
    .define_method("width",&AsciiSource::width)
    .define_method("height",&AsciiSource::height)
    .define_method("get_bytes_per_pixel",&AsciiSource::get_bytes_per_pixel);

  Data_Type<PngSource> rb_cPngSource =
    define_class<PngSource, RasterSource>("CPPPngSource")
    .define_constructor(Constructor<PngSource, std::string>(),Arg("filepath"))
    .define_method("width",&PngSource::width)
    .define_method("height",&PngSource::height)
    .define_method("get_bytes_per_pixel",&PngSource::get_bytes_per_pixel);

#ifdef CONTREK_HAS_TIFF
  Data_Type<TiffSource> rb_cTiffSource =
    define_class<TiffSource, RasterSource>("CPPTiffSource")
    .define_constructor(Constructor<TiffSource, std::string, bool>(),Arg("filepath"),Arg("suppress_warnings") = false)
    .define_method("width",&TiffSource::width)
    .define_method("height",&TiffSource::height)
    .define_method("get_bytes_per_pixel",&TiffSource::get_bytes_per_pixel)
    .define_method("geo_localization",[](TiffSource& self) {
      const GeoLocalization& geo = self.geo_localization();

      if (!geo.valid) return Object(Qnil);

      Hash transform;
      transform[Symbol("x_origin")] = geo.transform.x_origin;
      transform[Symbol("y_origin")] = geo.transform.y_origin;
      transform[Symbol("x_pixel_size")] = geo.transform.x_pixel_size;
      transform[Symbol("y_pixel_size")] = geo.transform.y_pixel_size;
      transform[Symbol("x_row_offset")] = geo.transform.x_row_offset;
      transform[Symbol("y_column_offset")] = geo.transform.y_column_offset;

      Hash crs;
      crs[Symbol("authority")] = geo.crs.authority;
      crs[Symbol("code")] = geo.crs.code;

      Hash result;
      result[Symbol("transform")] = transform;
      result[Symbol("crs")] = crs;

      return Object(result);
    });
#endif

  Data_Type<RasterStreamer> rb_cRasterStreamer =
    define_class<RasterStreamer>("CPPRasterStreamer")
    .define_constructor(Constructor<RasterStreamer, RasterSource&, uint32_t>(),Arg("source"),Arg("stripe_height"))
    .define_method("stripe_height",&RasterStreamer::stripe_height)
    .define_method("each",[](RasterStreamer& self, Bitmap& buffer) {
        VALUE block = rb_block_proc();
        self.each(
          buffer,
          [block](Bitmap& bitmap,uint32_t buffer_rows,std::size_t buffer_size, std::size_t buffer_read) {
            Rice::Data_Object<Bitmap> rb_bitmap(&bitmap);
            Rice::Object(block).call(
              "call",
              rb_bitmap,
              buffer_rows,
              buffer_size,
              buffer_read
            );
          }
        );
      }
    );

  Data_Type<Matcher> rb_cMatcher =
    define_class<Matcher>("CPPMatcher")
    .define_constructor(Constructor<Matcher, char>())
    .define_method("match", &Matcher::match);

  Data_Type<ValueNotMatcher> rb_cValueNotMatcher =
    define_class<ValueNotMatcher, Matcher>("CPPValueNotMatcher")
    .define_constructor(Constructor<ValueNotMatcher, char>())
    .define_method("match", &ValueNotMatcher::match);

  Data_Type<RGBMatcher> rb_cRGBMatcher =
    define_class<RGBMatcher, Matcher>("CPPRGBMatcher")
    .define_constructor(Constructor<RGBMatcher, unsigned int>())
    .define_method("match", &RGBMatcher::match);

  Data_Type<RGBNotMatcher> rb_cRGBNotMatcher =
    define_class<RGBNotMatcher, Matcher>("CPPRGBNotMatcher")
    .define_constructor(Constructor<RGBNotMatcher, unsigned int>())
    .define_method("match", &RGBNotMatcher::match);

  Data_Type<PolygonFinder> rb_cPolygonFinder =
    define_class<PolygonFinder>("CPPPolygonFinder")
    .define_constructor(Constructor<PolygonFinder, Bitmap*, Matcher*, Bitmap*, Options>(), Arg("bitmap"), Arg("matcher"), Arg("test_bitmap") = nullptr, Arg("options") = Rice::Hash(), Rice::Arg("yield_gvl") = true)
    .define_method("get_shapelines", &PolygonFinder::get_shapelines)
    .define_method("process_info", &PolygonFinder::process_info, Rice::Arg("yield_gvl") = true);

  Data_Type<VerticalPolygonFinder> rb_cVerticalPolygonFinder =
    define_class<VerticalPolygonFinder, PolygonFinder>("CPPVerticalPolygonFinder")
    .define_constructor(
      Constructor<VerticalPolygonFinder, Bitmap*, Matcher*, Bitmap*, Options>(),
      Arg("bitmap"),
      Arg("matcher"),
      Arg("test_bitmap") = nullptr,
      Arg("options") = Rice::Hash(),
      Rice::Arg("yield_gvl") = true
    );

  Data_Type<Finder> rb_cFinder =
    define_class<Finder>("CPPFinder")
    .define_constructor(Constructor<Finder, int, Bitmap*, Matcher*, Options>(), Arg("number_of_threads"), Arg("bitmap"), Arg("matcher"), Arg("options") = Rice::Hash(), Rice::Arg("yield_gvl") = true)
    .define_method("process_info", &Finder::process_info, Rice::Arg("yield_gvl") = true);

  Data_Type<Merger> rb_cMerger =
    define_class<Merger, Finder>("CPPMerger")
    .define_constructor(Constructor<Merger, int, Options>(), Arg("number_of_threads"), Arg("options") = Rice::Hash(), Rice::Arg("yield_gvl") = true)
    .define_method("add_tile", [](Merger& self, Object rb_result) {
      ProcessResult pr = Rice::detail::ruby_result_to_process_result(rb_result);
      self.add_tile(pr);
    })
    .define_method("process_info", &Merger::process_info, Rice::Arg("yield_gvl") = true);

  Data_Type<HorizontalMerger> rb_cHorizontalMerger =
    define_class<HorizontalMerger, Merger>("CPPHorizontalMerger")
    .define_constructor(Constructor<HorizontalMerger, int, Options>(), Arg("number_of_threads"), Arg("options") = Rice::Hash(), Arg("yield_gvl") = true);

  Data_Type<VerticalMerger> rb_cVerticalMerger =
    define_class<VerticalMerger, Merger>("CPPVerticalMerger")
    .define_constructor(Constructor<VerticalMerger, int, Options>(), Arg("number_of_threads"), Arg("options") = Rice::Hash(), Arg("yield_gvl") = true)
    .define_method("add_tile", [](VerticalMerger& self, Object rb_result) {
      ProcessResult pr = Rice::detail::ruby_result_to_process_result(rb_result);
      self.add_tile(pr);
        });

  Data_Type<OfstreamWrapper> rb_cstd_ofstream = define_class<OfstreamWrapper>("CPPOfstream");
    rb_cstd_ofstream.define_singleton_method("new", &create_ofstream);
    rb_cstd_ofstream.define_method("close",   [](OfstreamWrapper& self) { self.close(); });
    rb_cstd_ofstream.define_method("closed?", [](OfstreamWrapper& self) { return self.closed(); });
    rb_cstd_ofstream.define_method("rewind",  [](OfstreamWrapper& self) { self.rewind(); });
    rb_cstd_ofstream.define_method("read",    [](OfstreamWrapper& self) { return self.read(); });
    rb_cstd_ofstream.define_method("path",    [](OfstreamWrapper& self) { return self.path; });

  Data_Type<StreamingMerger> rb_cstreaming_merger = define_class<StreamingMerger, VerticalMerger>("CPPStreamingMerger");
    rb_cstreaming_merger.define_method("add_tile", [](StreamingMerger& self, Object rb_result, bool flush) {
      ProcessResult pr = Rice::detail::ruby_result_to_process_result(rb_result);
      self.add_tile(pr, flush);
    });

  Data_Type<SvgStreamingMerger> rb_csvgstreaming_merger = define_class<SvgStreamingMerger, StreamingMerger>("CPPSvgStreamingMerger");
  rb_csvgstreaming_merger.define_singleton_method("new", &create_svg_streaming_merger);
  Data_Type<GeoJsonStreamingMerger> rb_cgeojsonstreaming_merger = define_class<GeoJsonStreamingMerger, StreamingMerger>("CPPGeoJsonStreamingMerger");
  rb_cgeojsonstreaming_merger.define_singleton_method("new", &create_geo_json_streaming_merger);

  Data_Type<CallbackStreamingMerger> rb_ccallbackstreaming_merger = 
    define_class<CallbackStreamingMerger, StreamingMerger>("CPPCallbackStreamingMerger");
  rb_ccallbackstreaming_merger.define_singleton_method("new",&create_callback_streaming_merger);

  Module mContrek = define_module("Contrek");
  Module mCpp = define_module_under(mContrek, "Cpp");
  Data_Type<RubyResult> rb_cResult = define_class_under<RubyResult>(mCpp, "CPPResult")
    .define_constructor(Constructor<RubyResult>())
    .define_method("polygons", [](RubyResult& rr) { return rr.polygons; })
    .define_method("metadata", [](RubyResult& rr) { return rr.metadata; })
    .define_method("polygons=", [](RubyResult& rr, Object value) {
      rr.polygons = value;
      Rice::Data_Object<RubyResult> self(&rr);
      self.iv_set("@polygons_storage", value);
      return value;
    })
    .define_method("metadata=", [](RubyResult& rr, Object value) {
      rr.metadata = (Rice::Hash)value;
      Rice::Data_Object<RubyResult> self(&rr);
      self.iv_set("@metadata_storage", value);
      return value;
    });
}
