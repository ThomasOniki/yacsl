#pragma once

#include "yacsl/math/matrix.hpp"

namespace yacsl::math {

template <typename T> constexpr Mat4<T> translate(Vec3<T> motion) noexcept {
  return {{{
      {1, 0, 0, motion[0]},
      {0, 1, 0, motion[1]},
      {0, 0, 1, motion[2]},
      {0, 0, 0, 1},
  }}};
}

} // namespace yacsl::math
