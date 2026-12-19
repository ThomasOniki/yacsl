#pragma once

#include "yacsl/math/arithmetic.hpp"
#include "yacsl/type_aliases.hpp"

namespace yacsl::image {

enum class Format : u8 {
  _vec3     = 3 << 0,
  _vec4     = 4 << 0,
  _scalar8  = 1 << 3,
  _scalar32 = 4 << 3,
  _float    = 1 << 6,
  _u8       = _scalar8,
  _f32      = _scalar32 | _float,
  _reversed = 1 << 7,

  RGB_U8  = _vec3 | _u8,
  RGBA_U8 = _vec4 | _u8,
  BGR_U8  = _vec3 | _u8 | _reversed,
  BGRA_U8 = _vec4 | _u8 | _reversed,

  RGB_F32  = _vec3 | _f32,
  RGBA_F32 = _vec4 | _f32,
  BGR_F32  = _vec3 | _f32 | _reversed,
  BGRA_F32 = _vec4 | _f32 | _reversed,
};

template <Format F> struct Color;

template <> struct Color<Format::RGB_U8> {
  u8 r;
  u8 g;
  u8 b;
};
template <> struct Color<Format::RGBA_U8> {
  u8 r;
  u8 g;
  u8 b;
  u8 a;
};
template <> struct Color<Format::BGR_U8> {
  u8 b;
  u8 g;
  u8 r;
};
template <> struct Color<Format::BGRA_U8> {
  u8 b;
  u8 g;
  u8 r;
  u8 a;
};

template <> struct Color<Format::RGB_F32> {
  f32 r;
  f32 g;
  f32 b;
};
template <> struct Color<Format::RGBA_F32> {
  f32 r;
  f32 g;
  f32 b;
  f32 a;
};
template <> struct Color<Format::BGR_F32> {
  f32 b;
  f32 g;
  f32 r;
};
template <> struct Color<Format::BGRA_F32> {
  f32 b;
  f32 g;
  f32 r;
  f32 a;
};

template <Format F> constexpr bool operator==(Color<F> lhs, Color<F> rhs) {
  bool rgb_eq = lhs.r == rhs.r && lhs.g == rhs.g && lhs.b == rhs.b;
  if constexpr ((static_cast<u32>(F) & static_cast<u32>(Format::_vec4)) ==
                static_cast<u32>(Format::_vec4)) {
    return rgb_eq && lhs.a == rhs.a;
  }
  return rgb_eq;
}

template <Format To, Format From>
constexpr Color<To> convert(Color<From> from) noexcept {
  constexpr bool from_vec4 =
      (static_cast<u32>(From) & static_cast<u32>(Format::_vec4)) ==
      static_cast<u32>(Format::_vec4);
  constexpr bool to_vec4 =
      (static_cast<u32>(To) & static_cast<u32>(Format::_vec4)) ==
      static_cast<u32>(Format::_vec4);
  constexpr bool from_f32 =
      (static_cast<u32>(From) & static_cast<u32>(Format::_f32)) ==
      static_cast<u32>(Format::_f32);
  constexpr bool to_f32 =
      (static_cast<u32>(To) & static_cast<u32>(Format::_f32)) ==
      static_cast<u32>(Format::_f32);

  Color<Format::RGBA_F32> rgba_f32 = {};
  if constexpr (from_f32) {
    rgba_f32.r = from.r;
    rgba_f32.g = from.g;
    rgba_f32.b = from.b;
    if constexpr (from_vec4) {
      rgba_f32.a = from.a;
    }
  } else {
    rgba_f32.r = static_cast<f32>(from.r) / 255.0F;
    rgba_f32.g = static_cast<f32>(from.g) / 255.0F;
    rgba_f32.b = static_cast<f32>(from.b) / 255.0F;
    if (from_vec4) {
      rgba_f32.a = static_cast<f32>(from.a) / 255.0F;
    }
  }

  Color<To> ret = {};
  if constexpr (to_f32) {
    ret.r = rgba_f32.r;
    ret.g = rgba_f32.g;
    ret.b = rgba_f32.b;
    if constexpr (to_vec4) {
      ret.a = rgba_f32.a;
    }
  } else {
    ret.r = static_cast<u8>(rgba_f32.r * 255.0F);
    ret.g = static_cast<u8>(rgba_f32.g * 255.0F);
    ret.b = static_cast<u8>(rgba_f32.b * 255.0F);
    if constexpr (to_vec4) {
      ret.a = static_cast<u8>(rgba_f32.a * 255.0F);
    }
  }
  return ret;
}

constexpr Color<Format::RGBA_F32>
linear_to_srgb(Color<Format::RGBA_F32> linear) noexcept {
  return {
      .r = math::pow(linear.r, 2.2F),
      .g = math::pow(linear.g, 2.2F),
      .b = math::pow(linear.b, 2.2F),
      .a = linear.a,
  };
}
template <Format F>
constexpr Color<F> linear_to_srgb(Color<F> linear) noexcept {
  auto rgba_f32 = convert<Color<Format::RGBA_F32>>(linear);
  return convert<Color<F>>(linear_to_srgb(rgba_f32));
}

constexpr Color<Format::RGBA_F32>
srgb_to_linear(Color<Format::RGBA_F32> linear) noexcept {
  return {
      .r = math::pow(linear.r, 1.0F / 2.2F),
      .g = math::pow(linear.g, 1.0F / 2.2F),
      .b = math::pow(linear.b, 1.0F / 2.2F),
      .a = linear.a,
  };
}
template <Format F>
constexpr Color<F> srgb_to_linear(Color<F> linear) noexcept {
  auto rgba_f32 = convert<Color<Format::RGBA_F32>>(linear);
  return convert<Color<F>>(srgb_to_linear(rgba_f32));
}

enum class ColorSpace : u8 {
  sRGB   = 0,
  Linear = 1,
};
struct ColorSpaceConversion {
  ColorSpace original;
  ColorSpace target;
};

template <Format F>
constexpr Color<F> convert(Color<F>             color,
                           ColorSpaceConversion conversion) noexcept {
  auto rgba_f32 = convert<Format::RGBA_F32>(color);
  auto linear   = color;
  if (conversion.original == ColorSpace::sRGB) {
    linear = srgb_to_linear(rgba_f32);
  }
  auto ret = linear;
  if (conversion.target == ColorSpace::sRGB) {
    ret = linear_to_srgb(linear);
  }
  return convert<F>(ret);
}

} // namespace yacsl::image
