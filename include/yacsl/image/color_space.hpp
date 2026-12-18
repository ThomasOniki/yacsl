#pragma once

#include "yacsl/math/vector.hpp"
#include "yacsl/meta/same_as.hpp"
#include "yacsl/type_aliases.hpp"

namespace yacsl::image {

constexpr math::Vec3<f32> linear_to_srgb(math::Vec3<f32> linear) noexcept {
  return pow(linear, 2.2F);
}
constexpr math::Vec3<f32> srgb_to_linear(math::Vec3<f32> srgb) noexcept {
  return pow(srgb, 1.0F / 2.2F);
}

enum class ColorSpace : u8 {
  sRGB   = 0,
  Linear = 1,
};
enum class Format : u8 {
  RGB_U8,
  RGBA_U8,
  RGB_F32,
  RGBA_F32,
};

struct ColorSpaceConversion {
  ColorSpace original;
  ColorSpace target;
};

template <typename T>
concept ColorType = meta::OneOf<T, math::Vec3<f32>, math::Vec4<f32>,
                                math::Vec3<u8>, math::Vec4<u8>>;

template <ColorType To, ColorType From> To convert(From from) noexcept {
  math::Vec4<f32> f32x4;
  if (sizeof(from[0]) == 1) {
    f32x4[0] = static_cast<f32>(from[0]) / 255.0F;
    f32x4[1] = static_cast<f32>(from[1]) / 255.0F;
    f32x4[2] = static_cast<f32>(from[2]) / 255.0F;
  } else {
    f32x4[0] = from[0];
    f32x4[1] = from[1];
    f32x4[2] = from[2];
  }
  if (sizeof(from) / sizeof(from[0]) == 4) {
    if (sizeof(from[0]) == 1) {
      f32x4[3] = static_cast<f32>(from[3]) / 255.0F;
    } else {
      f32x4[3] = from[3];
    }
  }

  To ret = {};

  if (sizeof(ret[0]) == 1) {
    ret[0] = static_cast<u8>(f32x4[0] * 255.0F);
    ret[1] = static_cast<u8>(f32x4[1] * 255.0F);
    ret[2] = static_cast<u8>(f32x4[2] * 255.0F);
  } else {
    ret[0] = f32x4[0];
    ret[1] = f32x4[1];
    ret[2] = f32x4[2];
  }
  if (sizeof(ret) / sizeof(ret[0]) == 4) {
    if (sizeof(ret[0]) == 1) {
      ret[3] = static_cast<u8>(f32x4[3] * 255.0F);
    } else {
      ret[3] = f32x4[3];
    }
  }

  return ret;
}

constexpr math::Vec3<f32> convert(math::Vec3<f32>      color,
                                  ColorSpaceConversion conversion) noexcept {
  if (conversion.original == conversion.target) {
    return color;
  }
  if (conversion.original == ColorSpace::Linear &&
      conversion.target == ColorSpace::sRGB) {
    return pow(color, 2.2F);
  }
  return pow(color, 1.0F / 2.2F);
}

constexpr math::Vec3<u8> convert(math::Vec3<u8>       color,
                                 ColorSpaceConversion conversion) noexcept {
  auto converted = convert(math::Vec3<f32>(color) / 255.0F, conversion);
  return math::Vec3<u8>(converted * 255.0F);
}

constexpr math::Vec4<f32> convert(math::Vec4<f32>      color,
                                  ColorSpaceConversion conversion) noexcept {
  auto converted =
      convert(math::Vec3<f32>{color[0], color[1], color[2]}, conversion);
  return {converted[0], converted[1], converted[2], color[3]};
}

constexpr math::Vec4<u8> convert(math::Vec4<u8>       color,
                                 ColorSpaceConversion conversion) noexcept {
  auto converted =
      convert(math::Vec3<u8>{color[0], color[1], color[2]}, conversion);
  return {converted[0], converted[1], converted[2], color[3]};
}

} // namespace yacsl::image
