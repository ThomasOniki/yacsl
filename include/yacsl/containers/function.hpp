#pragma once

#include "yacsl/compiler/attributes.hpp"
#include "yacsl/containers/stack_array.hpp"
#include "yacsl/memory/allocator_type.hpp"
#include "yacsl/memory/arena.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/meta/qualifiers.hpp"
#include "yacsl/type_aliases.hpp"

namespace yacsl::containers {

template <typename F, usize BufSz = 8,
          memory::AllocatorType A = memory::MainArenaAllocator>
class Function;

template <typename Ret, typename... Args, usize BufSz, memory::AllocatorType A>
class Function<Ret(Args...), BufSz, A> {
public:
  Function(auto&& func);

  Function(Function const&)     = delete;
  Function(Function&&) noexcept = delete;

  ~Function() noexcept { _cleanup(_data, _allocator); }

  Function& operator=(this Function&, Function const&) = delete;
  Function& operator=(this Function&, Function&&)      = delete;

  template <typename Self> Ret operator()(this Self&& self, Args... args) {
    return memory::forward<Self>(self)._call(self._data,
                                             memory::forward<Args>(args)...);
  }

  [[nodiscard]] auto const& get_allocator() const noexcept {
    return _allocator;
  }

private:
  YACSL_NO_UNIQUE_ADDRESS A _allocator;

  alignas(8) YACSL_NO_UNIQUE_ADDRESS StackArray<u8, BufSz, usize> _fixed_buffer;

  void* _data = _fixed_buffer.data();

  void (*_cleanup)(void* func, A& alloc) = nullptr;
  Ret (*_call)(void* func, Args... args) = nullptr;
};

template <typename Ret, typename... Args, usize BufSz, memory::AllocatorType A>
Function<Ret(Args...), BufSz, A>::Function(auto&& func) {
  using Func = meta::RemoveReference<decltype(func)>;

  if constexpr (sizeof(Func) > sizeof(u8) * BufSz || alignof(Func) > 8) {
    _data = _allocator
                .allocate({
                    .size  = sizeof(Func),
                    .align = alignof(Func),
                })
                .data;

    _cleanup = [](void* data, A& alloc) {
      static_cast<Func*>(data)->~Func();
      alloc.deallocate({
          .data   = data,
          .layout = {.size = sizeof(Func), .align = alignof(Func)},
      });
    };
  } else {
    _cleanup = [](void* data, A& /*allocator*/) {
      static_cast<Func*>(data)->~Func();
    };
  }

  memory::construct_at(static_cast<Func*>(_data),
                       memory::forward<decltype(func)>(func));

  _call = [](void* data, Args... args) {
    return (*static_cast<Func*>(data))(memory::forward<Args>(args)...);
  };
}

#ifdef YACSL_LSP_ONLY
template Function<void(), 0>::Function(decltype([] {})& func);
template Function<void()>::Function(decltype([] {})&& func);
#endif

} // namespace yacsl::containers
