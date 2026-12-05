#pragma once

#include "yacsl/type_aliases.hpp"

namespace yacsl::math {

template <typename T>
constexpr T PI_TEMPLATE = static_cast<T>(3.141592653589793);

constexpr f32 PI_F32 = PI_TEMPLATE<f32>;
constexpr f64 PI_F64 = PI_TEMPLATE<f64>;

template <typename T> constexpr T to_radians(T degrees) noexcept {
  return degrees * (2 * PI_TEMPLATE<T> / 360);
}

} // namespace yacsl::math
