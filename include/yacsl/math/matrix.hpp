#pragma once

#include "yacsl/containers/stack_array.hpp"
#include "yacsl/math/vector.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/meta/concepts.hpp"
#include "yacsl/type_aliases.hpp"

namespace yacsl::math {

template <meta::Arithmetic T, usize Rows, usize Cols,
          meta::Integral SizeT = u32>
class Matrix;

template <meta::Arithmetic T, meta::Integral SizeT = u32>
using Mat2 = Matrix<T, 2, 2, SizeT>;
template <meta::Arithmetic T, meta::Integral SizeT = u32>
using Mat3 = Matrix<T, 3, 3, SizeT>;
template <meta::Arithmetic T, meta::Integral SizeT = u32>
using Mat4 = Matrix<T, 4, 4, SizeT>;

template <meta::Arithmetic T, usize Rows, usize Cols, meta::Integral SizeT>
class Matrix {
public:
  template <typename Self>
  [[nodiscard]] constexpr auto&& operator[](this Self&& self, SizeT row,
                                            SizeT column) noexcept {
    return memory::forward<Self>(self).data_[row][column];
  }

  template <typename Self>
  [[nodiscard]] constexpr auto&& operator[](this Self&& self,
                                            SizeT       row) noexcept {
    return memory::forward<Self>(self).data_[row];
  }

  constexpr Matrix<T, Cols, Rows, SizeT>
  transpose(this Matrix const& self) noexcept {
    Matrix<T, Cols, Rows, SizeT> ret;
    for (SizeT row = 0; row < Rows; ++row) {
      for (SizeT col = 0; col < Cols; ++col) {
        ret[col, row] = self[row, col];
      }
    }
    return ret;
  }

  template <usize N>
  [[nodiscard]] constexpr Matrix<T, Rows, N, SizeT>
  operator*(this Matrix const&               self,
            Matrix<T, Cols, N, SizeT> const& other) noexcept {
    Matrix<T, N, Rows, SizeT> result;
    for (SizeT i = 0; i < N; ++i) {
      result[i] = self * other.transpose()[i];
    }
    return result.transpose();
  }

  [[nodiscard]] constexpr Vector<T, Rows, SizeT>
  operator*(this Matrix const&            self,
            Vector<T, Cols, SizeT> const& other) noexcept {
    Vector<T, Rows, SizeT> result = {};
    for (SizeT row = 0; row < Rows; ++row) {
      for (SizeT col = 0; col < Cols; ++col) {
        result[row] += self[row, col] * other[col];
      }
    }
    return result;
  }

  constexpr Matrix& operator*=(this Matrix& self, T factor) noexcept {
    for (usize row = 0; row < Rows; ++row) {
      for (usize col = 0; col < Cols; ++col) {
        self[row, col] *= factor;
      }
    }
    return self;
  }
  [[nodiscard]] constexpr Matrix operator*(this Matrix& self,
                                           T            factor) noexcept {
    Matrix result = self;
    result *= factor;
    return result;
  }

  template <typename Self> auto flat_slice(this Self&& self) noexcept {
    return memory::forward<Self>(self).data_.slice();
  }
  template <typename Self> auto flat_reversed_slice(this Self&& self) noexcept {
    return memory::forward<Self>(self).data_.reversed_slice();
  }

  template <typename Self> auto bytes(this Self&& self) noexcept {
    return memory::forward<Self>(self).data_.bytes();
  }

  [[nodiscard]] constexpr bool operator==(this Matrix const&,
                                          Matrix const&) noexcept = default;

public:
  containers::StackArray<math::Vector<T, Cols, SizeT>, Rows, SizeT> data_;
};

} // namespace yacsl::math
