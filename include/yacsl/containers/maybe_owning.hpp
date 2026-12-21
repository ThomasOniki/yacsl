#pragma once

#include "yacsl/containers/union.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/meta/qualifiers.hpp"

namespace yacsl::containers {

template <typename T> class MaybeOwning {
public:
  MaybeOwning(T&& value) noexcept : _data(memory::move(value)) {}
  MaybeOwning(T& ref) noexcept : _data(&ref) {}

  template <typename... Args>
  static MaybeOwning owning(Args&&... args) noexcept {
    return T(memory::forward<Args>(args)...);
  }

  template <typename Self> auto&& get(this Self&& self) noexcept {
    if (self._data.template is_a<T*>()) {
      return memory::forward<meta::CopyCVRef<Self&&, T>>(
          *self._data.template get_unchecked<T*>());
    }
    return memory::forward<Self>(self)._data.template get_unchecked<T>();
  }

private:
  Union<T, T*> _data;
};

} // namespace yacsl::containers
