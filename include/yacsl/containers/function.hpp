#pragma once

#include "yacsl/compiler/attributes.hpp"
#include "yacsl/containers/stack_array.hpp"
#include "yacsl/memory/allocator_type.hpp"
#include "yacsl/memory/arena.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/meta/concepts.hpp"
#include "yacsl/meta/qualifiers.hpp"
#include "yacsl/meta/same_as.hpp"
#include "yacsl/type_aliases.hpp"

namespace yacsl::containers {

template <typename F, usize BufSz = 8,
          memory::AllocatorType A = memory::MainArenaAllocator>
class Function;

template <typename Ret, typename... Args, usize BufSz, memory::AllocatorType A>
class Function<Ret(Args...), BufSz, A> {
public:
  template <typename F>
  Function(F&& func)
    requires(requires(Args... args) {
              {
                func(memory::forward<Args>(args)...)
              } -> meta::ConvertibleTo<Ret>;
            } && !meta::SameAs<meta::RemoveCVRef<F>, Function>)
      : _call([](void* data, Args... args) -> Ret {
          using Func = meta::RemoveReference<F>;
          return (*static_cast<Func*>(data))(memory::forward<Args>(args)...);
        }),
        _smf([](void* pself, SMF smf, void* arg) {
          using Func = meta::RemoveReference<F>;
          auto& self = *static_cast<Function*>(pself);

          bool alloc = sizeof(Func) > sizeof(u8) * BufSz || alignof(Func) > 8;

          if (smf == SMF::Destroy) {
            static_cast<Func*>(self._data)->~Func();
            if (alloc) {
              self._allocator.deallocate({.data   = self._data,
                                          .layout = {
                                              .size  = sizeof(Func),
                                              .align = alignof(Func),
                                          }});
            }
            return;
          }

          if (smf == SMF::Copy) {
            if (alloc) {
              self._data = self._allocator
                               .allocate({
                                   .size  = sizeof(Func),
                                   .align = alignof(Func),
                               })
                               .data;
            }
          }

          auto func = static_cast<Func*>(self._data);
          if (smf == SMF::Copy) {
            memory::construct_at(func, *static_cast<Func const*>(arg));
          } else if (smf == SMF::Move) {
            memory::construct_at(func, memory::move(*static_cast<Func*>(arg)));
            static_cast<Func*>(arg)->~Func();
          }
        }) {
    using Func = meta::RemoveReference<F>;

    if constexpr (sizeof(Func) > sizeof(u8) * BufSz || alignof(Func) > 8) {
      _data = _allocator
                  .allocate({
                      .size  = sizeof(Func),
                      .align = alignof(Func),
                  })
                  .data;
    }
    memory::construct_at(static_cast<Func*>(_data), memory::forward<F>(func));
  }

  constexpr Function() noexcept = default;

  constexpr ~Function() noexcept {
    if (_call != nullptr) {
      _smf(this, SMF::Destroy, nullptr);
    }
  }

  Function(Function const& other) noexcept
      : _allocator(other._allocator), _call(other._call), _smf(other._smf) {
    if (other._call != nullptr) {
      _smf(this, SMF::Copy, other._data);
    }
  }

  Function(Function&& other) noexcept
      : _allocator(memory::move(other._allocator)), _call(other._call),
        _smf(other._smf) {
    if (other._call != nullptr) {
      if (other._data == other._fixed_buffer.data()) {
        _smf(this, SMF::Move, other._data);
      } else {
        _data = other._data;
      }
      other._call = nullptr;
    }
  }

  auto& operator=(this Function& self, Function const& other) noexcept {
    if (self._call != nullptr) {
      self._smf(&self, SMF::Destroy, nullptr);
    }
    self._allocator = other._allocator;
    self._call      = other._call;
    if (other._call != nullptr) {
      self._smf = other._smf;
      self._smf(&self, SMF::Copy, other._data);
    }
    return self;
  }

  auto& operator=(this Function& self, Function&& other) noexcept {
    if (self._call != nullptr) {
      self._smf(&self, SMF::Destroy, nullptr);
    }
    self._allocator = memory::move(other._allocator);
    self._call      = other._call;
    if (other._call != nullptr) {
      self._smf = other._smf;
      if (other._data == other._fixed_buffer.data()) {
        self._smf(&self, SMF::Move, other._data);
      } else {
        self._data = other._data;
      }
      other._call = nullptr;
    }
    return self;
  }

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

  enum class SMF : u8 {
    Destroy,
    Move,
    Copy,
  };

  Ret (*_call)(void* func, Args... args)        = nullptr;
  void (*_smf)(void* pself, SMF smf, void* arg) = nullptr;
};

#ifdef YACSL_LSP_ONLY
template Function<void(), 0>::Function(decltype([] {})& func);
template Function<void()>::Function(decltype([] {})&& func);
#endif

} // namespace yacsl::containers
