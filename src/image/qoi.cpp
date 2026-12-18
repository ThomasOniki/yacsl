#include "yacsl/containers/stack_array.hpp"
#include "yacsl/debug/log.hpp"
#include "yacsl/image/color_space.hpp"
#include "yacsl/image/image.hpp"
#include "yacsl/math/vector.hpp"
#include "yacsl/memory/bytes_of.hpp"
#include "yacsl/ranges/slice.hpp"
#include "yacsl/type_aliases.hpp"

namespace yacsl::image {

using Color = math::Vec4<u8>;
using debug::log_error;
using memory::bytes_of;

namespace {
struct State {
  ranges::Slice<u8 const>           encoded;
  Decoded                           decoded;
  Format                            format       = Format::RGBA_U8;
  ColorSpaceConversion              color_spaces = {};
  Color                             prev_color   = {};
  containers::StackArray<Color, 64> color_arr    = {};
};
} // namespace

static void decode_chunk(State* state) noexcept {
  Color color       = state->prev_color;
  u8    byte0       = state->encoded[0];
  u32   pixel_count = 1;
  state->encoded.remove_prefix(1);
  if (byte0 == 0B1111'1110 || byte0 == 0B1111'1111) {
    color[0] = state->encoded[0];
    color[1] = state->encoded[1];
    color[2] = state->encoded[2];
    state->encoded.remove_prefix(3);
    if (byte0 == 0B1111'1111) {
      color[3] = state->encoded[3];
      state->encoded.remove_prefix(1);
    }
  } else {
    switch (byte0 >> 6) {
    case 0B00:
      color = state->color_arr[byte0 & 0B11'1111];
      break;
    case 0B01:
      color[0] += (byte0 >> 4) & 0B11;
      color[1] += (byte0 >> 2) & 0B11;
      color[2] += (byte0 >> 0) & 0B11;
      break;
    case 0B10: {
      u8 diff_g = byte0 & 0B11'1111;
      u8 byte1  = state->encoded[1];
      color[1] += diff_g;
      color[0] += (byte1 >> 4) & 0B1111 + diff_g;
      color[2] += (byte1 >> 0) & 0B1111 + diff_g;
      state->encoded.remove_prefix(1);
    }
    case 0B11:
      pixel_count += (u32{byte0} & 0B11'1111);
      break;
    default:
      break;
    }
    state->encoded.remove_prefix(1);
  }
  u32 index = (color[0] * 3 + color[1] * 5 + color[2] * 7 + color[3] * 11) % 64;
  state->color_arr[index] = color;
  state->prev_color       = color;

  auto with_color_space = convert(math::Vec4<f32>(color), state->color_spaces);

  auto rgb_u8   = convert<math::Vec3<u8>>(with_color_space);
  auto rgba_u8  = convert<math::Vec4<u8>>(with_color_space);
  auto rgb_f32  = convert<math::Vec3<f32>>(with_color_space);
  auto rgba_f32 = convert<math::Vec4<f32>>(with_color_space);

  ranges::Slice<u8 const> color_bytes = [&] {
    switch (state->format) {
    case Format::RGB_U8:
      return bytes_of(rgb_u8);
    case Format::RGBA_U8:
      return bytes_of(rgba_u8);
    case Format::RGB_F32:
      return bytes_of(rgb_f32);
    case Format::RGBA_F32:
      return bytes_of(rgba_f32);
    [[unlikely]] default:
    }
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

  if (state->encoded[0] != 3 && state->encoded[0] != 4) {
    log_error("[QOI decoder] Invalid channels field {}", state->encoded[0]);
    return false;
  }
  state->encoded.remove_prefix(1);

  if (state->encoded[0] != 0 && state->encoded[0] != 1) {
    log_error("[QOI decoder] Invalid color space {}", state->encoded[0]);
    return false;
  }
  state->color_spaces.original = static_cast<ColorSpace>(state->encoded[0]);
  state->encoded.remove_prefix(1);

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
    return DecodeError::InvalidContents;
  }

  while (state.decoded.data.len() !=
         state.decoded.size[0] * state.decoded.size[1]) {
    if (encoded.len() < 8) {
      log_error("[QOI decoder] Too short");
      return DecodeError::InvalidContents;
    }
    decode_chunk(&state);
  }

  containers::StackArray<u8, 8, usize> end = {0, 0, 0, 0, 0, 0, 0, 1};
  if (encoded.len() != end.len() || encoded != end.slice()) {
    return DecodeError::InvalidContents;
  }

  return state.decoded;
}

} // namespace yacsl::image
