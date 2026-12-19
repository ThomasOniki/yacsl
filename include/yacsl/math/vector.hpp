#pragma once

#include "yacsl/containers/stack_array.hpp"
#include "yacsl/math/arithmetic.hpp"
#include "yacsl/math/trigonometry.hpp"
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
    return memory::forward<Self>(self)._data[index];
  }

  [[nodiscard]] constexpr T operator*(this Vector const& self,
                                      Vector const&      other) noexcept {
    T ret = 0;
    for (SizeT i = 0; i < static_cast<SizeT>(N); ++i) {
      ret += self._data[i] * other._data[i];
    }
    return ret;
  }

  constexpr Vector& operator*=(this Vector& self, T scalar) noexcept {
    for (SizeT i = 0; i < static_cast<SizeT>(N); ++i) {
      self._data[i] *= scalar;
    }
    return self;
  }
  [[nodiscard]] constexpr Vector operator*(this Vector const& self,
                                           T                  scalar) noexcept {
    Vector ret = self;
    ret *= scalar;
    return ret;
  }

  constexpr Vector& operator/=(this Vector& self, T scalar) noexcept {
    for (SizeT i = 0; i < static_cast<SizeT>(N); ++i) {
      self._data[i] /= scalar;
    }
    return self;
  }
  [[nodiscard]] constexpr Vector operator/(this Vector const& self,
                                           T                  scalar) noexcept {
    Vector ret = self;
    ret /= scalar;
    return ret;
  }

  constexpr Vector& operator+=(this Vector&  self,
                               Vector const& other) noexcept {
    for (SizeT i = 0; i < N; ++i) {
      self._data[i] += other._data[i];
    }
    return self;
  }
  [[nodiscard]] constexpr Vector operator+(this Vector const& self,
                                           Vector const&      other) noexcept {
    Vector ret = self;
    ret += other;
    return ret;
  }

  constexpr Vector& operator-=(this Vector&  self,
                               Vector const& other) noexcept {
    for (SizeT i = 0; i < N; ++i) {
      self._data[i] -= other._data[i];
    }
    return self;
  }
  [[nodiscard]] constexpr Vector operator-(this Vector const& self,
                                           Vector const&      other) noexcept {
    Vector ret = self;
    ret -= other;
    return ret;
  }

  [[nodiscard]] constexpr T length(this Vector const& self) noexcept {
    return math::sqrt(self * self);
  }

  [[nodiscard]] constexpr Vector normalized(this Vector const& self) noexcept {
    return self / self.length();
  }

  template <typename Self> auto slice(this Self&& self) noexcept {
    return memory::forward<Self>(self)._data.slice();
  }
  template <typename Self> auto reversed_slice(this Self&& self) noexcept {
    return memory::forward<Self>(self)._data.reversed_slice();
  }
  template <typename Self> auto bytes(this Self&& self) noexcept {
    return memory::forward<Self>(self)._data.bytes();
  }

  template <typename Self> auto begin(this Self&& self) noexcept {
    return memory::forward<Self>(self)._data.begin();
  }
  template <typename Self> auto end(this Self&& self) noexcept {
    return memory::forward<Self>(self)._data.end();
  }

  [[nodiscard]] constexpr bool operator==(this Vector const&,
                                          Vector const&) noexcept = default;

  template <typename U, typename SizeU>
  explicit constexpr
  operator Vector<U, N, SizeU>(this Vector const& self) noexcept {
    Vector<U, N, SizeU> ret = {};
    for (SizeT i = 0; i < N; ++i) {
      ret._data[i] = static_cast<U>(self._data[i]);
    }
    return ret;
  }

public:
  containers::StackArray<T, N, SizeT> _data;
};

template <typename T, usize N, typename SizeT>
constexpr Vector<T, N, SizeT> pow(Vector<T, N, SizeT> num, T exp) noexcept {
  Vector<T, N, SizeT> ret = {};
  for (SizeT i = 0; i < static_cast<SizeT>(N); ++i) {
    ret[i] = pow(num[i], exp);
  }
  return ret;
}

} // namespace yacsl::math
