#pragma once

#include "yacsl/type_aliases.hpp"

namespace yacsl::memory {

template <typename SizeT = usize> struct RawMemory {
  struct Layout {
    SizeT size;
    SizeT align;
  };

  void*  data;
  Layout layout;
};

} // namespace yacsl::memory
