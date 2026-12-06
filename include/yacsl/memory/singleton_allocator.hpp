#pragma once

#include "yacsl/containers/nttp_string.hpp"
#include "yacsl/memory/allocator_type.hpp"
#include "yacsl/memory/raw_memory.hpp"

namespace yacsl::memory {

template <AllocatorType A, containers::NTTPString Name, bool ThreadLocal = true>
class SingletonAllocator {
public:
  using SizeT = A::SizeT;

  static constexpr A& get()
    requires ThreadLocal
  {
    static thread_local A instance;
    return instance;
  }
  static constexpr A& get()
    requires(!ThreadLocal)
  {
    static A instance;
    return instance;
  }

  [[nodiscard]] auto allocate(this SingletonAllocator /*self*/,
                              RawMemory<SizeT>::Layout layout) noexcept {
    return get().allocate(layout);
  }
  void deallocate(this SingletonAllocator /*self*/,
                  RawMemory<SizeT> mem) noexcept {
    get().deallocate(mem);
  }
  auto reallocate_nocopy(this SingletonAllocator /*self*/, RawMemory<SizeT> mem,
                         SizeT new_size) {
    return get().reallocate_nocopy(mem, new_size);
  }

  [[nodiscard]] constexpr bool operator==(this SingletonAllocator /*self*/,
                                          SingletonAllocator /*other*/) {
    return true;
  }
};

} // namespace yacsl::memory
