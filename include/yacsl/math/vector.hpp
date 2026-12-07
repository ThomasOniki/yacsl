#pragma once

#include "yacsl/containers/stack_array.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/type_aliases.hpp"

namespace yacsl::math {

template <typename T, usize N, typename SizeT = u32> class Vector;

template <typename T, typename SizeT = u32> using Vec2 = Vector<T, 2, SizeT>;
template <typename T, typename SizeT = u32> using Vec3 = Vector<T, 3, SizeT>;
template <typename T, typename SizeT = u32> using Vec4 = Vector<T, 4, SizeT>;

template <typename T, usize N, typename SizeT> class Vector {
public:
  template <typename Self>
  [[nodiscard]] constexpr auto&& operator[](this Self&& self, SizeT index) {
    return memory::forward<Self>(self).data_[index];
  }

  [[nodiscard]] constexpr T operator*(this Vector const& self,
                                      Vector const&      other) noexcept {
    T ret = 0;
    for (usize i = 0; i < N; ++i) {
      ret += self.data_[i] * other.data_[i];
    }
  }

  [[nodiscard]] constexpr Vector& operator*=(this Vector& self,
                                             T            scalar) noexcept {
    for (usize i = 0; i < N; ++i) {
      self.data_[i] *= scalar;
    }
    return self;
  }
  [[nodiscard]] constexpr Vector operator*(this Vector const& self,
                                           T                  scalar) noexcept {
    Vector ret = self;
    ret *= scalar;
    return ret;
  }

  [[nodiscard]] constexpr Vector& operator/=(this Vector& self,
                                             T            scalar) noexcept {
    for (usize i = 0; i < N; ++i) {
      self.data_[i] /= scalar;
    }
    return self;
  }
  [[nodiscard]] constexpr Vector operator/(this Vector const& self,
                                           T                  scalar) noexcept {
    Vector ret = self;
    ret /= scalar;
    return ret;
  }

  template <typename Self> auto slice(this Self&& self) noexcept {
    return memory::forward<Self>(self).data_.slice();
  }
  template <typename Self> auto reversed_slice(this Self&& self) noexcept {
    return memory::forward<Self>(self).data_.reversed_slice();
  }
  template <typename Self> auto bytes(this Self&& self) noexcept {
    return memory::forward<Self>(self).data_.bytes();
  }

  [[nodiscard]] constexpr bool operator==(this Vector const&,
                                          Vector const&) noexcept = default;

public:
  containers::StackArray<T, N, SizeT> data_;
};

} // namespace yacsl::math
