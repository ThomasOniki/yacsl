#pragma once

#include "yacsl/compiler/attributes.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/meta/qualifiers.hpp"
#include "yacsl/ranges/slice.hpp"
#include "yacsl/type_aliases.hpp"

namespace yacsl::memory {

template <typename T>
ranges::Slice<meta::CopyCV<T, u8>>
bytes_of(T&& value YACSL_LIFETIMEBOUND) noexcept {
  return {
      reinterpret_cast<meta::CopyCV<T, u8>*>(&memory::forward<T>(value)),
      sizeof(value),
  };
}

} // namespace yacsl::memory
