#pragma once

#include "yacsl/compiler/attributes.hpp"
#include "yacsl/containers/stack_array_storage.hpp"
#include "yacsl/memory/allocator_type.hpp"
#include "yacsl/memory/arena.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/meta/concepts.hpp"
#include "yacsl/meta/same_as.hpp"
#include "yacsl/meta/type_identity.hpp"
#include "yacsl/ranges/initializer_list.hpp"
#include "yacsl/ranges/integer_range.hpp"
#include "yacsl/ranges/slice.hpp"
#include "yacsl/type_aliases.hpp"

namespace yacsl::containers {

template <typename T, usize N = 0,
          memory::AllocatorType A     = memory::MainArenaAllocator,
          meta::Integral        SizeT = usize>
class Vector;

template <typename T, usize N = 0,
          memory::AllocatorType A = memory::MainArenaAllocator>
using Vector32 = Vector<T, N, A, u32>;

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
class Vector {
public:
  constexpr Vector() noexcept = default;
  constexpr explicit Vector(A const& allocator) noexcept
      : _allocator(allocator) {}

  constexpr Vector(ranges::InitializerList<T> init, A const& allocator = A())
      : Vector(ranges::Slice<T const, SizeT>(init), allocator) {}

  template <meta::RangeOf<T const> Range>
  constexpr Vector(Range const& range, A const& allocator = A());

  constexpr explicit Vector(SizeT len, A const& allocator = A());

  constexpr explicit Vector(SizeT len, T const& value,
                            A const& allocator = A());

  constexpr Vector(Vector const& other) : Vector(other, other._allocator) {}
  constexpr Vector(Vector&& other) noexcept;
  constexpr Vector(Vector const& other, meta::TypeIdentity<A> const& allocator);

  // NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved)
  constexpr Vector(Vector&&                     other,
                   meta::TypeIdentity<A> const& allocator) noexcept;

  constexpr ~Vector() noexcept { free(); }

  constexpr Vector& operator=(this Vector& self YACSL_LIFETIMEBOUND,
                              Vector const&     other);
  constexpr Vector& operator=(this Vector& self YACSL_LIFETIMEBOUND,
                              Vector&&          other) noexcept;

  template <typename... Args>
  constexpr T& push(this Vector& self, Args&&... args);

  constexpr T& push(this Vector& self, T&& value) {
    return self.push<>(memory::move(value));
  }

  template <meta::RangeLike R>
    requires(requires(R range) {
      { T(*range.begin()) };
    })
  constexpr ranges::Slice<T> push_range(this Vector& self, R const& range) {
    SizeT const old_len = self._len;
    if constexpr (requires(R with_size) {
                    { static_cast<SizeT>(with_size.len()) };
                  }) {
      self.reserve(self._len + static_cast<SizeT>(range.len()));
    } else if constexpr (requires(R with_size) {
                           { static_cast<SizeT>(with_size.size()) };
                         }) {
      self.reserve(self._len + static_cast<SizeT>(range.size()));
    }
    for (auto&& value : range) {
      self.push(value);
    }
    return {self._data + old_len, self.end()};
  }

  constexpr ranges::Slice<T> push_range(this Vector&               self,
                                        ranges::InitializerList<T> init) {
    return self.push_range<>(init);
  }
  constexpr ranges::Slice<T> push_range(this Vector&           self,
                                        ranges::Slice<T const> slice) {
    return self.push_range<>(slice);
  }

  constexpr void pop(this Vector& self, SizeT count) noexcept {
    SizeT end = self._len - count;
    while (self._len > end) {
      self._data[--self._len].~T();
    }
  }

  constexpr T pop(this Vector& self) noexcept {
    T popped = memory::move(self._data[--self._len]);
    self._data[self._len].~T();
    return popped;
  }

  constexpr ranges::Slice<T, SizeT> grow(this Vector& self YACSL_LIFETIMEBOUND,
                                         SizeT             count) noexcept {
    self.resize(self._len + count);
    return {self.end() - count, count};
  }

  constexpr void clear(this Vector& self) noexcept { self.pop(self._len); }

  constexpr void reserve(this Vector& self, SizeT capacity);
  constexpr void resize(this Vector& self, SizeT count);

  constexpr void shrink_to_fit(this Vector& self) {
    self.definitely_reserve(self._len);
  }

  [[nodiscard]] constexpr SizeT len(this Vector const& self) noexcept {
    return self._len;
  }
  [[nodiscard]] constexpr SizeT capacity(this Vector const& self) noexcept {
    return self._capacity;
  }

  template <typename Self>
  [[nodiscard]] constexpr meta::CopyCV<Self, T>*
  data(this Self&& self YACSL_LIFETIMEBOUND) noexcept {
    return memory::forward<Self>(self)._data;
  }

  template <typename Self>
  [[nodiscard]] constexpr auto&&
  operator[](this Self&& self YACSL_LIFETIMEBOUND, SizeT index) noexcept {
    return memory::forward<meta::CopyCVRef<Self&&, T>>(
        memory::forward<Self>(self)._data[static_cast<usize>(index)]);
  }

  template <typename Self>
  [[nodiscard]] constexpr auto
  slice(this Self&& self YACSL_LIFETIMEBOUND) noexcept
      -> ranges::Slice<meta::CopyCV<Self, T>, SizeT> {
    return {
        memory::forward<Self>(self)._data,
        memory::forward<Self>(self)._len,
    };
  }
  template <typename Self>
  [[nodiscard]] constexpr auto
  reversed_slice(this Self&& self YACSL_LIFETIMEBOUND) noexcept
      -> ranges::ReversedSlice<meta::CopyCV<Self, T>, SizeT> {
    return {
        memory::forward<Self>(self)._data,
        memory::forward<Self>(self)._len,
    };
  }
  template <typename Self>
  [[nodiscard]] constexpr auto
  bytes(this Self&& self YACSL_LIFETIMEBOUND) noexcept {
    return memory::forward<Self>(self).slice().bytes();
  }

  [[nodiscard]] constexpr ranges::IntegerRange<SizeT>
  indices(this Vector const& self) noexcept {
    return {0, self._len};
  }

  template <typename Self>
  [[nodiscard]] constexpr auto&&
  first(this Self&& self YACSL_LIFETIMEBOUND) noexcept {
    return memory::forward<Self>(self)[0];
  }
  template <typename Self>
  [[nodiscard]] constexpr auto&&
  last(this Self&& self YACSL_LIFETIMEBOUND) noexcept {
    return memory::forward<Self>(self)[self._len - 1];
  }

  template <typename Self>
  [[nodiscard]] constexpr auto
  begin(this Self&& self YACSL_LIFETIMEBOUND) noexcept {
    return memory::forward<Self>(self)._data;
  }
  template <typename Self>
  [[nodiscard]] constexpr auto
  end(this Self&& self YACSL_LIFETIMEBOUND) noexcept {
    return memory::forward<Self>(self)._data + memory::forward<Self>(self)._len;
  }

  template <meta::RangeOf<T> R>
  constexpr bool operator==(this Vector const& self, R const& range) {
    SizeT index = 0;
    for (auto const& value : range) {
      if (value != self._data[index]) {
        return false;
      }
      if (++index > self._len) {
        return false;
      }
    }
    return index == self._len;
  }

private:
  void maybe_alloc(this Vector& self, SizeT count); // if size > N

  void free(this Vector& self);

  template <typename Copied> void copy(this Vector& self, Copied const* data);
  void                            move(this Vector& self, T* data);

  void definitely_reserve(this Vector& self, SizeT capacity);

private:
  YACSL_NO_UNIQUE_ADDRESS StackArrayStorage<T, N, SizeT> _fixed_buffer = {};
  YACSL_NO_UNIQUE_ADDRESS A                              _allocator;

  T*    _data     = _fixed_buffer.data();
  SizeT _len      = 0;
  SizeT _capacity = _fixed_buffer.len();
};

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
template <meta::RangeOf<T const> Range>
constexpr Vector<T, N, A, SizeT>::Vector(Range const& range, A const& allocator)
    : _allocator(allocator) {
  constexpr bool has_len = requires(Range with_size) {
    { static_cast<SizeT>(with_size.len()) };
  };
  constexpr bool has_size = requires(Range with_size) {
    { static_cast<SizeT>(with_size.size()) };
  };
  if constexpr (has_size || has_len) {
    if constexpr (has_len) {
      _len = static_cast<SizeT>(range.len());
    } else {
      _len = static_cast<SizeT>(range.size());
    }
    maybe_alloc(_len);
    if constexpr (requires(Range with_ptr) {
                    { with_ptr.data() } -> meta::OneOf<T*, T const*>;
                  }) {
      copy(range.data());
    } else if constexpr (requires(Range with_ptr) {
                           { with_ptr.begin() } -> meta::OneOf<T*, T const*>;
                         }) {
      copy(range.begin());
    } else if constexpr (requires(Range indexable) {
                           { indexable[0] } -> meta::ConvertibleTo<T>;
                         }) {
      for (SizeT i = 0; i < _len; ++i) {
        memory::construct_at(_data + i, range[i]);
      }
    } else {
      auto iter = range.begin();
      for (SizeT i = 0; i < _len; ++iter, ++i) {
        memory::construct_at(_data + i, *iter);
      }
    }
  } else {
    for (auto&& element : range) {
      push(memory::forward<decltype(element)>(element));
    }
  }
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
constexpr Vector<T, N, A, SizeT>::Vector(SizeT len, A const& allocator)
    : _allocator(allocator), _len(len) {
  maybe_alloc(_len);
  for (SizeT i = 0; i < len; ++i) {
    memory::construct_at(_data + i);
  }
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
constexpr Vector<T, N, A, SizeT>::Vector(SizeT len, T const& value,
                                         A const& allocator)
    : _allocator(allocator), _len(len) {
  maybe_alloc(_len);
  for (SizeT i = 0; i < len; ++i) {
    memory::construct_at(_data + i, value);
  }
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
constexpr Vector<T, N, A, SizeT>::Vector(Vector const&                other,
                                         meta::TypeIdentity<A> const& allocator)
    : _allocator(allocator), _len(other._len) {
  maybe_alloc(_len);
  copy(other._data);
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
constexpr Vector<T, N, A, SizeT>::Vector(Vector&& other) noexcept
    : _allocator(memory::move(other._allocator)), _len(other._len),
      _capacity(other._capacity) {
  if constexpr (N > 0) {
    if (other._data == other._fixed_buffer.data()) {
      move(other._data);
      other.clear();
      other._data     = nullptr;
      other._capacity = 0;
      return;
    }
  }
  _data       = other._data;
  other._data = nullptr;
  other._len = other._capacity = 0;
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
constexpr Vector<T, N, A, SizeT>::Vector(
    // NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved)
    Vector&& other, meta::TypeIdentity<A> const& allocator) noexcept
    : _allocator(allocator), _len(other._len), _capacity(other._capacity) {
  if constexpr (N > 0) {
    if (other._data == other._fixed_buffer.data()) {
      move(other._data);
      other.clear();
      other._data     = nullptr;
      other._capacity = 0;
      return;
    }
  }
  _data       = other._data;
  other._data = nullptr;
  other._len = other._capacity = 0;
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
constexpr Vector<T, N, A, SizeT>&
Vector<T, N, A, SizeT>::operator=(this Vector& self YACSL_LIFETIMEBOUND,
                                  Vector const&     other) {
  if (&other == &self) [[unlikely]] {
    return self;
  }
  if (self._allocator == other._allocator) {
    self.clear();
    self._allocator = other._allocator;
    self.reserve(other._len);
  } else {
    self.free();
    self._allocator = other._allocator;
    self.maybe_alloc(other._len);
  }
  self._len = other._len;
  self.copy(other._data);

  return self;
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
constexpr Vector<T, N, A, SizeT>&
Vector<T, N, A, SizeT>::operator=(this Vector& self YACSL_LIFETIMEBOUND,
                                  Vector&&          other) noexcept {
  if (self._allocator != other._allocator) {
    self.free();
    self._allocator = memory::move(other._allocator);
    self._len       = other._len;
    self.maybe_alloc(self._len);
    self.move(other._data);
    other.clear();
    if (N == 0 || other._data != other._fixed_buffer.data()) {
      self._allocator.deallocate({
          .data   = reinterpret_cast<u8*>(other._data),
          .layout = {.size = other._capacity * sizeof(T), .align = alignof(T)},
      });
    }
  } else if (N > 0 && other._data == other._fixed_buffer.data()) {
    // If other can use _fixed_buffer, than so can self so there is no need
    // for reserve(other._len)
    self.clear();
    self._allocator = memory::move(other._allocator);
    self._len       = other._len;
    self.move(other._data);
    other.clear();
  } else {
    self.free();
    self._allocator = memory::move(other._allocator);
    self._data      = other._data;
    self._len       = other._len;
    self._capacity  = other._capacity;
  }
  other._len = other._capacity = 0;
  other._data                  = nullptr;
  return self;
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
template <typename... Args>
constexpr T& Vector<T, N, A, SizeT>::push(this Vector& self, Args&&... args) {
  if (self._len == self._capacity) [[unlikely]] {
    self.definitely_reserve(static_cast<SizeT>(self._capacity * 2 + 1));
  }
  return *memory::construct_at(self._data + self._len++,
                               memory::forward<Args>(args)...);
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
constexpr void Vector<T, N, A, SizeT>::reserve(this Vector& self,
                                               SizeT        capacity) {
  if (capacity > self._capacity) {
    self.definitely_reserve(capacity);
  }
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
constexpr void Vector<T, N, A, SizeT>::resize(this Vector& self, SizeT count) {
  if (self._len >= count) {
    if constexpr (meta::TriviallyDestructible<T>) {
      self._len = count;
    } else {
      self.pop(count - self._len);
    }
  } else {
    self.reserve(count);
    for (; self._len < count; ++self._len) {
      memory::construct_at(self._data + self._len);
    }
  }
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
void Vector<T, N, A, SizeT>::maybe_alloc(this Vector& self, SizeT count) {
  if (N == 0 || count > static_cast<SizeT>(N)) {
    self._capacity = count;
    self._data = static_cast<T*>(self._allocator
                                     .allocate({.size = static_cast<A::SizeT>(
                                                    self._capacity * sizeof(T)),
                                                .align = alignof(T)})
                                     .data);
  }
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
void Vector<T, N, A, SizeT>::free(this Vector& self) {
  self.clear();
  if (N == 0 || self._data != self._fixed_buffer.data()) {
    self._allocator.deallocate({
        .data = self._data,
        .layout =
            {
                .size  = static_cast<A::SizeT>(self._capacity) * sizeof(T),
                .align = alignof(T),
            },
    });
  }
  self._data     = self._fixed_buffer.data();
  self._capacity = self._fixed_buffer.len();
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
void Vector<T, N, A, SizeT>::definitely_reserve(this Vector& self,
                                                SizeT        capacity) {
  T* old_data = self._data;
  self._data  = reinterpret_cast<T*>(
      self._allocator
          .allocate({.size  = static_cast<A::SizeT>(capacity) * sizeof(T),
                     .align = alignof(T)})
          .data);
  self.move(old_data);

  for (SizeT i = 0; i < self._len; ++i) {
    old_data[i].~T();
  }

  if constexpr (N > 0) {
    if (old_data != self._fixed_buffer.data()) {
      self._allocator.deallocate({
          .data   = old_data,
          .layout = {.size  = static_cast<A::SizeT>(self._capacity) * sizeof(T),
                     .align = alignof(T)},
      });
    }
  } else {
    self._allocator.deallocate({
        .data = old_data,
        .layout =
            {
                .size  = static_cast<A::SizeT>(self._capacity) * sizeof(T),
                .align = alignof(T),
            },
    });
  }
  self._capacity = capacity;
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
template <typename Copied>
void Vector<T, N, A, SizeT>::copy(this Vector& self, Copied const* data) {
  for (SizeT i = 0; i < self._len; ++i) {
    memory::construct_at(self._data + i, data[i]);
  }
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
void Vector<T, N, A, SizeT>::move(this Vector& self, T* data) {
  if constexpr (meta::TriviallyCopyable<T>) {
    if (self._len > 0) {
      memory::copy(ranges::Slice{data, static_cast<usize>(self._len)},
                   self._data);
    }
  } else {
    for (SizeT i = 0; i < self._len; ++i) {
      memory::construct_at(self._data + i, memory::move(data[i]));
    }
  }
}

} // namespace yacsl::containers

#ifdef YACSL_LSP_ONLY
template class yacsl::containers::Vector<int>; // Instantiates to avoid
                                               // 'arena.hpp is unused'.
#endif
