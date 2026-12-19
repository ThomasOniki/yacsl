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

template <typename T> constexpr Mat4<T> rotate_x(T radians) {
  return {{{
      {1, 0, 0, 0},
      {0, cos(radians), -sin(radians), 0},
      {0, sin(radians), cos(radians), 0},
      {0, 0, 0, 1},
  }}};
}

template <typename T> struct ProjectionOpts {
  // width/height
  T aspect;
  T fov;
  T znear;
  T zfar;
};
template <typename T> constexpr Mat4<T> project(ProjectionOpts<T> opts) {
  auto focal_len = opts.znear * yacsl::math::tan(opts.fov / 2);
  return {{{
      {focal_len, 0, 0, 0},
      {0, opts.aspect * focal_len, 0, 0},
      {0, 0, opts.zfar / (opts.zfar - opts.znear),
       -(opts.zfar * opts.znear) / (opts.zfar - opts.znear)},
      {0, 0, 1, 0},
  }}};
}

} // namespace yacsl::math
