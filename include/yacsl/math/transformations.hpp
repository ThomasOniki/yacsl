#pragma once

#include "yacsl/math/matrix.hpp"
#include "yacsl/math/trigonometry.hpp"

namespace yacsl::math {

template <typename T> constexpr Mat4<T> identity() noexcept {
  return {{{
      {1, 0, 0, 0},
      {0, 1, 0, 0},
      {0, 0, 1, 0},
      {0, 0, 0, 1},
  }}};
}

template <typename T> constexpr Mat4<T> translate(Vec3<T> motion) noexcept {
  return {{{
      {1, 0, 0, motion[0]},
      {0, 1, 0, motion[1]},
      {0, 0, 1, motion[2]},
      {0, 0, 0, 1},
  }}};
}

template <typename T> constexpr Mat4<T> rotate_y(T radians) {
  return {{{
      {cos(radians), 0, -sin(radians), 0},
      {0, 1, 0, 0},
      {sin(radians), 0, cos(radians), 0},
      {0, 0, 0, 1},
  }}};
}

} // namespace yacsl::math
