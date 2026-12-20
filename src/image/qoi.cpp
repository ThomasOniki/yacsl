#include "yacsl/compiler/pragmas.hpp"
#include "yacsl/containers/result.hpp"
#include "yacsl/containers/stack_array.hpp"
#include "yacsl/debug/log.hpp"
#include "yacsl/debug/panic.hpp"
#include "yacsl/image/color_space.hpp"
#include "yacsl/image/image.hpp"
#include "yacsl/math/vector.hpp"
#include "yacsl/memory/bytes_of.hpp"
#include "yacsl/ranges/slice.hpp"
#include "yacsl/type_aliases.hpp"

namespace yacsl::image {

using debug::log_error;
using memory::bytes_of;

namespace {
struct State {
  ranges::Slice<u8 const> encoded;
  Decoded                 decoded;
  Format                  format       = Format::RGBA_U8;
  ColorSpaceConversion    color_spaces = {};
  Color<Format::RGBA_U8>  prev_color   = {.r = 0, .g = 0, .b = 0, .a = 255};
  containers::StackArray<Color<Format::RGBA_U8>, 64> color_arr = {};
};
} // namespace

static void decode_chunk(State* state) noexcept {
  Color<Format::RGBA_U8> color       = state->prev_color;
  u8                     byte0       = state->encoded.remove_first();
  u32                    pixel_count = 1;
  if (byte0 == 0B1111'1110 || byte0 == 0B1111'1111) {
    color.r = state->encoded.remove_first();
    color.g = state->encoded.remove_first();
    color.b = state->encoded.remove_first();
    if (byte0 == 0B1111'1111) {
      color.a = state->encoded.remove_first();
    }
  } else {
    switch (byte0 >> 6) {
    case 0B00:
      color = state->color_arr[byte0];
      break;
    case 0B01:
      color.r += ((byte0 >> 4) & 0B11) - 2;
      color.g += ((byte0 >> 2) & 0B11) - 2;
      color.b += ((byte0 >> 0) & 0B11) - 2;
      break;
    case 0B10: {
      i32 diff_g = (byte0 & 0B11'1111) - 32;
      u8  byte1  = state->encoded.remove_first();
      color.r += ((byte1 >> 4) & 0B1111) - 8 + diff_g;
      color.g += diff_g;
      color.b += ((byte1 >> 0) & 0B1111) - 8 + diff_g;
      break;
    }
    case 0B11:
      pixel_count = 1 + (u32{byte0} & 0B11'1111);
      break;
    default:
      break;
    }
  }

  u32 index = (color.r * 3 + color.g * 5 + color.b * 7 + color.a * 11) % 64;
  state->color_arr[index] = color;
  state->prev_color       = color;

  auto with_color_space =
      convert(convert<Format::RGBA_F32>(color), state->color_spaces);

  auto rgb_u8   = convert<Format::RGB_U8>(with_color_space);
  auto rgba_u8  = convert<Format::RGBA_U8>(with_color_space);
  auto rgb_f32  = convert<Format::RGB_F32>(with_color_space);
  auto rgba_f32 = convert<Format::RGBA_F32>(with_color_space);
  auto bgr_u8   = convert<Format::BGR_U8>(with_color_space);
  auto bgra_u8  = convert<Format::BGRA_U8>(with_color_space);
  auto bgr_f32  = convert<Format::BGR_F32>(with_color_space);
  auto bgra_f32 = convert<Format::BGRA_F32>(with_color_space);

  ranges::Slice<u8 const> color_bytes = [&] {
    YACSL_GCC_OR_CLANG_PRAGMA(GCC diagnostic push)
    YACSL_GCC_OR_CLANG_PRAGMA(GCC diagnostic ignored "-Wswitch-enum")
    switch (state->format) {
      // clang-format off
    case Format::RGB_U8:   return bytes_of(rgb_u8);
    case Format::RGBA_U8:  return bytes_of(rgba_u8);
    case Format::RGB_F32:  return bytes_of(rgb_f32);
    case Format::RGBA_F32: return bytes_of(rgba_f32);
    case Format::BGR_U8:   return bytes_of(bgr_u8);
    case Format::BGRA_U8:  return bytes_of(bgra_u8);
    case Format::BGR_F32:  return bytes_of(bgr_f32);
    case Format::BGRA_F32: return bytes_of(bgra_f32);
    // clang-format on
    default:
      debug::unreachable("[QOI decoder] invalid format {}", state->format);
    }
    YACSL_GCC_OR_CLANG_PRAGMA(GCC diagnostic pop)
  }();

  for (u32 i = 0; i < pixel_count; ++i) {
    state->decoded.data.push_range(color_bytes);
  }
}

[[nodiscard]]
static bool decode_header(State* state) noexcept {
  // header: 14B
  // end marker: 8B
  if (state->encoded.len() < 14 + 8) {
    log_error("[QOI decoder] Too short");
    return false;
  }

  if (!state->encoded.remove_prefix({reinterpret_cast<u8 const*>("qoif"), 4})) {
    log_error("[QOI decoder] Invalid QOI magic (\"qoif\")");
    return false;
  }

  state->decoded.size = {
      u32{state->encoded[0]} << 24 | u32{state->encoded[1]} << 16 |
          u32{state->encoded[2]} << 8 | u32{state->encoded[3]},
      u32{state->encoded[4]} << 24 | u32{state->encoded[5]} << 16 |
          u32{state->encoded[6]} << 8 | u32{state->encoded[7]},
  };
  state->encoded.remove_prefix(8);

  if (state->decoded.size[0] != 0 && state->decoded.size[1] == 0) {
    log_error("[QOI decoder] width != 0 but height == 0");
    return false;
  }
  if (state->decoded.size[0] == 0 && state->decoded.size[1] != 0) {
    log_error("[QOI decoder] width == 0 but height != 0");
    return false;
  }
  state->decoded.data.reserve(state->decoded.size[0] * state->decoded.size[1]);

  u8 channels = state->encoded.remove_first();
  if (channels != 3 && channels != 4) {
    log_error("[QOI decoder] Invalid channels field {}", channels);
    return false;
  }

  u8 color_space = state->encoded.remove_first();
  if (color_space != 0 && color_space != 1) {
    log_error("[QOI decoder] Invalid color space {}", color_space);
    return false;
  }
  state->color_spaces.original =
      color_space == 0 ? ColorSpace::sRGB : ColorSpace::Linear;

  return true;
}

containers::Result<Decoded, DecodeError>
decode_qoi(ranges::Slice<u8 const> encoded, Format format,
           ColorSpace color_space) noexcept {
  State state = {
      .encoded      = encoded,
      .decoded      = {},
      .format       = format,
      .color_spaces = {.original = {}, .target = color_space},
  };

  if (!decode_header(&state)) {
    log_error("[QOI decoder] Invalid header");
    return DecodeError::InvalidContents;
  }

  u32 format_size = (static_cast<u32>(format) & 0B111) *
                    ((static_cast<u32>(format) >> 3) & 0B111);
  while (state.decoded.data.len() / format_size <
         state.decoded.size[0] * state.decoded.size[1]) {
    if (state.encoded.len() < 8) {
      log_error("[QOI decoder] Too short");
      return DecodeError::InvalidContents;
    }
    decode_chunk(&state);
  }

  containers::StackArray<u8, 8, usize> end = {0, 0, 0, 0, 0, 0, 0, 1};
  if (state.encoded.len() != 8) {
    log_error("[QOI decoder] {} bytes were remaining instead of the expected 8 "
              "for the end marker. decoded.data.len(): {}",
              state.encoded.len(), state.decoded.data.len());
    return DecodeError::InvalidContents;
  }
  if (state.encoded != end.slice()) {
    log_error("[QOI decoder] end marker {} invalid (should be {})",
              state.encoded, end);
    return DecodeError::InvalidContents;
  }

  return state.decoded;
}

} // namespace yacsl::image
