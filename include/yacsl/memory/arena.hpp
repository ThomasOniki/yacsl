#pragma once

#include "yacsl/compiler/attributes.hpp"
#include "yacsl/compiler/export.hpp"
#include "yacsl/math/arithmetic.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/memory/raw_memory.hpp"
#include "yacsl/meta/concepts.hpp"
#include "yacsl/ranges/slice.hpp"
#include "yacsl/type_aliases.hpp"
#include "yacsl/utils/constants.hpp"

namespace yacsl::memory {

class Arena {
public:
  using SizeT = uptr;

  explicit constexpr Arena(usize capacity) noexcept
      : _initial_capacity(math::round_up_to_multiple(capacity, 4096ZU)) {}
  explicit constexpr Arena() noexcept = default;

  Arena(Arena const& other) noexcept
      : _initial_capacity(other._initial_capacity) {}
  Arena& operator=(this Arena& self YACSL_LIFETIMEBOUND,
                   Arena const&     other) noexcept {
    self.free_all();
    self._initial_capacity = other._initial_capacity;
    return self;
  }

  Arena(Arena&& other) noexcept
      : _begin(other._begin), _end(other._end), _ptr(other._ptr),
        _initial_capacity(other._initial_capacity) {
    other._begin = other._end = other._ptr = 0;
  }
  Arena& operator=(this Arena& self YACSL_LIFETIMEBOUND,
                   Arena&&          other) noexcept {
    self.free_all();
    self._begin            = other._begin;
    self._end              = other._end;
    self._ptr              = other._ptr;
    self._initial_capacity = other._initial_capacity;
    other._begin = other._end = other._ptr = 0;
    return self;
  }

  constexpr ~Arena() noexcept = default;

  template <meta::TriviallyDestructible T, typename... Args>
  [[nodiscard]] T& push(this Arena& self, Args&&... args) {
    // bytes has to be mutable to not cast away const in the reinterpret_cast
    // NOLINTNEXTLINE(misc-const-correctness)
    auto bytes = self.allocate({.size = sizeof(T), .align = alignof(T)});
    return *memory::construct_at(static_cast<T*>(bytes.data),
                                 memory::forward<Args>(args)...);
  }

  template <meta::TriviallyDestructible T>
  [[nodiscard]] ranges::Slice<T, SizeT> push_array(this Arena& self,
                                                   SizeT       count) {
    // bytes has to be mutable to not cast away const in the reinterpret_cast
    // NOLINTNEXTLINE(misc-const-correctness)
    auto bytes =
        self.allocate({.size = sizeof(T) * count, .align = alignof(T)});
    auto* allocated = reinterpret_cast<T*>(bytes.data);

    for (SizeT i = 0; i < count; ++i) {
      memory::construct_at(allocated + i);
    }
    return {allocated, count};
  }

  [[nodiscard]] RawMemory<SizeT>
  allocate(this Arena& self, RawMemory<SizeT>::Layout layout) noexcept {
    auto u_align = static_cast<usize>(layout.align);
    uptr top     = self._ptr;
    top          = math::round_up_to_multiple(top, u_align);
    uptr ret     = top;
    top += layout.size;

    if (top > self._end) [[unlikely]] {
      self.reserve(static_cast<usize>(self._end - self._begin) * 2 +
                   layout.size);

      top = self._ptr;
      top = math::round_up_to_multiple(top, u_align);
      ret = top;
      top += layout.size;
    }

    // NOLINTNEXTLINE(performance-no-int-to-ptr)
    self._ptr = top;
    // NOLINTNEXTLINE(performance-no-int-to-ptr)
    return {.data = reinterpret_cast<void*>(ret), .layout = layout};
  }

  void deallocate(this Arena& self, RawMemory<SizeT> mem) noexcept {
    if (reinterpret_cast<uptr>(mem.data) + mem.layout.size == self._ptr) {
      self._ptr = reinterpret_cast<uptr>(mem.data);
    }
  }

  [[nodiscard]] RawMemory<SizeT> reallocate_nocopy(this Arena&      self,
                                                   RawMemory<SizeT> mem,
                                                   SizeT new_size) noexcept {
    auto new_ptr = self._ptr + new_size - mem.layout.size;
    if (reinterpret_cast<uptr>(mem.data) + mem.layout.size == self._ptr &&
        new_ptr <= self._end) {
      self._ptr = new_ptr;
      return {
          .data   = mem.data,
          .layout = {.size = new_size, .align = mem.layout.align},
      };
    }
    return self.allocate({.size = new_size, .align = mem.layout.align});
  }

  [[nodiscard]] constexpr bool operator==(this Arena const& self,
                                          Arena const&      other) noexcept {
    return &self == &other;
  }

  friend constexpr void swap(Arena& lhs, Arena& rhs) noexcept {
    Arena tmp = move(lhs);
    lhs       = move(rhs);
    rhs       = move(tmp);
  }

  void free_all(this Arena& self) noexcept YACSL_API;

public:
  class Scope {
  public:
    explicit Scope(YACSL_LIFETIMEBOUND Arena& arena)
        : _arena(arena), _ptr(arena._ptr) {}
    Scope(Scope const&)     = delete;
    Scope(Scope&&) noexcept = delete;
    ~Scope() noexcept YACSL_API;
    Scope& operator=(Scope const&)     = delete;
    Scope& operator=(Scope&&) noexcept = delete;

  private:
    Arena& _arena;
    uptr   _ptr;
  };

private:
  void reserve(this Arena& self, usize capacity) noexcept YACSL_API;

private:
  uptr  _begin            = 0;
  uptr  _end              = 0;
  uptr  _ptr              = 0;
  usize _initial_capacity = 64 * utils::KiB;
};

class MainArenaAllocator {
public:
  thread_local static inline constinit Arena INSTANCE = Arena();

  using SizeT = Arena::SizeT;

  [[nodiscard]] auto allocate(this MainArenaAllocator /*self*/,
                              RawMemory<SizeT>::Layout layout) noexcept {
    return INSTANCE.allocate(layout);
  }
  void deallocate(this MainArenaAllocator /*self*/,
                  RawMemory<SizeT> mem) noexcept {
    INSTANCE.deallocate(mem);
  }
  auto reallocate_nocopy(this MainArenaAllocator /*self*/, RawMemory<SizeT> mem,
                         SizeT new_size) {
    return INSTANCE.reallocate_nocopy(mem, new_size);
  }

  [[nodiscard]] constexpr bool operator==(this MainArenaAllocator /*self*/,
                                          MainArenaAllocator /*other*/) {
    return true;
  }
};

class ArenaSwapper {
public:
  constexpr ArenaSwapper(Arena& arena) : _arena(&arena) {
    swap(MainArenaAllocator::INSTANCE, arena);
  }
  constexpr ~ArenaSwapper() noexcept {
    swap(MainArenaAllocator::INSTANCE, *_arena);
  }

  ArenaSwapper(ArenaSwapper&&)                            = delete;
  auto operator=(this ArenaSwapper&, ArenaSwapper&&)      = delete;
  ArenaSwapper(ArenaSwapper const&)                       = delete;
  auto operator=(this ArenaSwapper&, ArenaSwapper const&) = delete;

private:
  Arena* _arena;
};

} // namespace yacsl::memory
