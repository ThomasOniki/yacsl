#pragma once

#include "yacsl/containers/option.hpp"
#include "yacsl/containers/stack_array.hpp"
#include "yacsl/containers/stack_storage.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/meta/limits.hpp"
#include "yacsl/threads/atomic.hpp"
#include "yacsl/type_aliases.hpp"
#include "yacsl/utils/nil.hpp"
#include <sched.h>

namespace yacsl::threads {

template <typename T, usize N> class MPMCRingBuffer {
public:
  MPMCRingBuffer() noexcept {
    for (usize i = 0; i < N; ++i) {
      _slots[i].epoch.store(i, MemoryOrder::SeqCst);
    }
  }

  ~MPMCRingBuffer() noexcept = default;

  MPMCRingBuffer(MPMCRingBuffer const&)            = delete;
  MPMCRingBuffer(MPMCRingBuffer&&)                 = delete;
  MPMCRingBuffer& operator=(MPMCRingBuffer const&) = delete;
  MPMCRingBuffer& operator=(MPMCRingBuffer&&)      = delete;

  template <typename... Args>
  T& emplace(this MPMCRingBuffer& self, Args&&... args) {
    usize write = self._write.fetch_add(1, MemoryOrder::Relaxed);
    usize index = write % N;
    while (self._slots[index].epoch.load(MemoryOrder::Acquire) != write) {
      sched_yield();
    }
    self._slots[index].value.construct(memory::forward<Args>(args)...);
    self._slots[index].epoch.store(write + 1, MemoryOrder::Release);
    return *self._slots[index].value;
  }

  T& push(this MPMCRingBuffer& self, T&& value) {
    return self.emplace(memory::move(value));
  }
  T& push(this MPMCRingBuffer& self, T const& value) {
    return self.emplace(value);
  }

  T pop(this MPMCRingBuffer& self) noexcept {
    usize read  = self._read.fetch_add(1, MemoryOrder::Relaxed);
    usize index = read % N;
    while (self._slots[index].epoch.load(MemoryOrder::Acquire) != read + 1) {
      sched_yield();
    }
    T ret = memory::move(*self._slots[index].value);
    self._slots[index].value.destruct();
    self._slots[index].epoch.store(read + N, MemoryOrder::Release);
    return ret;
  }

  template <typename... Args>
  bool try_emplace(this MPMCRingBuffer& self, Args&&... args) {
    for (;;) {
      usize write = self._write.load(MemoryOrder::Relaxed);
      usize index = write % N;
      usize diff  = self._slots[index].epoch.load(MemoryOrder::Acquire) - write;
      if (diff == 0) {
        if (self._write.compare_exchange_weak(
                write, write + 1, MemoryOrder::Relaxed, MemoryOrder::Relaxed)) {
          self._slots[index].value.construct(memory::forward<Args>(args)...);
          self._slots[index].epoch.store(write + 1, MemoryOrder::Release);
          return true;
        }
        // If CAS fails, another producer wrote it between _write.load and
        // _write.CAS so we retry.
        continue;
      }
      // Since usize has a finite precision and wraps to 0 on overflow and max
      // on underflow, there is no way to truly know if the write pointer is
      // ahead of the epoch. This assumes that there are less than
      // meta::Limits<usize>::MAX/2 threads. If the assumption holds and
      // diff > max/2, then the true signed infinite precision difference must
      // be negative and have wrapped around to become a big number. Otherwise
      // it must be positive. If the true difference is negative, epoch < write.
      // This means that the slot hasn't been poped yet; the queue is full.
      if (diff > meta::Limits<usize>::MAX / 2) {
        return false;
      }
      // If epoch > write, another producer changed the epoch between
      // _write.load and epoch.load so we retry.
    }
  }

  bool try_push(this MPMCRingBuffer& self, T&& value) {
    return self.try_emplace(memory::move(value));
  }
  bool try_push(this MPMCRingBuffer& self, T const& value) {
    return self.try_emplace(value);
  }

  containers::Option<T> try_pop(this MPMCRingBuffer& self) noexcept {
    for (;;) {
      usize read  = self._read.load(MemoryOrder::Relaxed);
      usize index = read % N;
      usize diff =
          self._slots[index].epoch.load(MemoryOrder::Acquire) - (read + 1);
      if (diff == 0) {
        if (self._read.compare_exchange_weak(
                read, read + 1, MemoryOrder::Relaxed, MemoryOrder::Relaxed)) {
          T ret = *self._slots[index].value;
          self._slots[index].value.destruct();
          self._slots[index].epoch.store(read + N, MemoryOrder::Release);
          return ret;
        }
        continue;
      }
      if (diff > meta::Limits<usize>::MAX / 2) {
        return utils::NIL;
      }
    }
  }

private:
  struct Slot {
    containers::StackStorage<T> value;
    Atomic<usize>               epoch;
  };
  containers::StackArray<Slot, N, usize> _slots;
  alignas(128) Atomic<usize> _write = 0;
  alignas(128) Atomic<usize> _read  = 0;
};

} // namespace yacsl::threads
