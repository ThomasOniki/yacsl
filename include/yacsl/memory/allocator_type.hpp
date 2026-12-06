#pragma once

#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/memory/raw_memory.hpp"
#include "yacsl/meta/same_as.hpp"

namespace yacsl::memory {

template <typename A>
concept AllocatorType =
    requires(A allocator, A::SizeT size, RawMemory<typename A::SizeT> mem) {
      { allocator.allocate(mem.layout) } -> meta::SameAs<decltype(mem)>;
      { allocator.deallocate(mem) } -> meta::SameAs<void>;
      { allocator.reallocate_nocopy(mem, size) } -> meta::SameAs<decltype(mem)>;
      { allocator == allocator } -> meta::SameAs<bool>;

      A();
      A(allocator);
      A(memory::move(allocator));
      allocator = allocator;
      allocator = memory::move(allocator);
    };

} // namespace yacsl::memory
