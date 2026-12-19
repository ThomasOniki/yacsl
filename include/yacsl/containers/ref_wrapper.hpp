#pragma once

#include "yacsl/compiler/attributes.hpp"
#include "yacsl/memory/lifetimes.hpp"

namespace yacsl::containers {

template <typename T> class RefWrapper {
public:
  RefWrapper(T& value YACSL_LIFETIMEBOUND) noexcept : _ptr(&value) {}

  template <typename Self>
  [[nodiscard]] constexpr auto&&
  get(this Self&& self YACSL_LIFETIMEBOUND) noexcept {
    return memory::forward<meta::CopyCVRef<Self&&, T>>(
        *memory::forward<Self>(self)._ptr);
  }
  template <typename Self>
  [[nodiscard]] constexpr auto&&
  operator*(this Self&& self YACSL_LIFETIMEBOUND) {
    return memory::forward<meta::CopyCVRef<Self&&, T>>(
        *memory::forward<Self>(self)._ptr);
  }
  template <typename Self>
  [[nodiscard]] constexpr meta::CopyCV<Self, T>*
  operator->(this Self&& self YACSL_LIFETIMEBOUND) {
    return memory::forward<Self>(self)._ptr;
  }

private:
  T* _ptr;
};

} // namespace yacsl::containers
