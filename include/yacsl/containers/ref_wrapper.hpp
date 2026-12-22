#pragma once

#include "yacsl/compiler/attributes.hpp"
#include "yacsl/memory/lifetimes.hpp"

namespace yacsl::containers {

template <typename T> class RefWrapper {
public:
  RefWrapper(T& value YACSL_LIFETIMEBOUND) noexcept : _ptr(&value) {}

  [[nodiscard]] constexpr T& get(this RefWrapper const& self) noexcept {
    return *self._ptr;
  }
  [[nodiscard]] constexpr auto&& operator*(this RefWrapper const& self) {
    return *self._ptr;
  }
  [[nodiscard]] constexpr T*
  operator->(this RefWrapper const& self YACSL_LIFETIMEBOUND) {
    return self._ptr;
  }

private:
  T* _ptr;
};

} // namespace yacsl::containers
