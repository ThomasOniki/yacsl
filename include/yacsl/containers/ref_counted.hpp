#pragma once

#include "yacsl/compiler/attributes.hpp"
#include "yacsl/memory/allocator_type.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/threads/atomic.hpp"

namespace yacsl::containers {

template <typename T, memory::AllocatorType A, meta::Integral SizeT = usize,
          auto Increment = [](SizeT& count) { ++count; },
          auto Decrement = [](SizeT& count) { return --count; }>
class RefCounted {
public:
  RefCounted(T const& value) : RefCounted(value, A()) {}
  RefCounted(T&& value) : RefCounted(memory::move(value), A()) {}

  explicit RefCounted(T const& value, A allocator)
      : _ptr(allocator.template allocate<Data>(1).data()) {
    memory::construct_at(_ptr, value, 1, memory::move(allocator));
  }
  explicit RefCounted(T&& value, A allocator)
      : _ptr(allocator.template allocate<Data>(1).data()) {
    memory::construct_at(_ptr, memory::move(value), 1, memory::move(allocator));
  }

  RefCounted(RefCounted const& other) noexcept : _ptr(other._ptr) {
    Increment(_ptr->count);
  }
  RefCounted(RefCounted&& other) noexcept : _ptr(other._ptr) {
    other._ptr = nullptr;
  }
  RefCounted& operator=(this RefCounted&  self,
                        RefCounted const& other) noexcept {
    self.release();
    self._ptr = other._ptr;
    Increment(self._ptr->count);
  }
  RefCounted& operator=(this RefCounted& self, RefCounted&& other) noexcept {
    self.release();
    self._ptr  = other._ptr;
    other._ptr = nullptr;
  }

  ~RefCounted() noexcept { release(); }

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
  void release(this RefCounted& self) {
    if (self._ptr == nullptr) {
      return;
    }
    if (Decrement(self._ptr->count) > 0) {
      return;
    }
    A alloc = memory::move(self._ptr->alloc);
    self._ptr->~Data();
    alloc.template free<Data>(self._ptr);
  }

private:
  struct Data {
    T                         value;
    SizeT                     count;
    YACSL_NO_UNIQUE_ADDRESS A alloc;
  };
  Data* _ptr;
};

template <typename T, memory::AllocatorType A, meta::Integral SizeT = usize>
using AtomicRefCounted =
    RefCounted<T, A, threads::Atomic<SizeT>,
               [](threads::Atomic<SizeT>& count) {
                 count.fetch_add(1, threads::MemoryOrder::Relaxed);
               },
               [](threads::Atomic<SizeT>& count) {
                 return count.sub_fetch(1, threads::MemoryOrder::AcqRel);
               }>;

} // namespace yacsl::containers
