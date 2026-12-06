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
      : allocator_(allocator) {}

  constexpr Vector(ranges::InitializerList<T> init, A const& allocator = A())
      : Vector(ranges::Slice<T const, SizeT>(init), allocator) {}

  template <meta::RangeOf<T const> Range>
  constexpr Vector(Range const& range, A const& allocator = A());

  constexpr explicit Vector(SizeT len, A const& allocator = A());

  constexpr explicit Vector(SizeT len, T const& value,
                            A const& allocator = A());

  constexpr Vector(Vector const& other) : Vector(other, other.allocator_) {}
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

  template <meta::RangeLike R>
    requires(requires(R range) {
      { T(*range.begin()) };
    })
  constexpr ranges::Slice<T> push_range(this Vector& self, R const& range) {
    SizeT const old_len = self.len_;
    if constexpr (requires(R with_size) {
                    { static_cast<SizeT>(with_size.len()) };
                  }) {
      self.reserve(self.len_ + static_cast<SizeT>(range.len()));
    } else if constexpr (requires(R with_size) {
                           { static_cast<SizeT>(with_size.size()) };
                         }) {
      self.reserve(self.len_ + static_cast<SizeT>(range.size()));
    }
    for (auto&& value : range) {
      self.push(value);
    }
    return {self.data_ + old_len, self.end()};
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
    SizeT end = self.len_ - count;
    while (self.len_ > end) {
      self.data_[--self.len_].~T();
    }
  }

  constexpr T pop(this Vector& self) noexcept {
    T popped = memory::move(self.data_[--self.len_]);
    self.data_[self.len_].~T();
    return popped;
  }

  constexpr void clear(this Vector& self) noexcept { self.pop(self.len_); }

  constexpr void reserve(this Vector& self, SizeT capacity);
  constexpr void resize(this Vector& self, SizeT count);

  constexpr void shrink_to_fit(this Vector& self) {
    self.definitely_reserve(self.len_);
  }

  [[nodiscard]] constexpr SizeT len(this Vector const& self) noexcept {
    return self.len_;
  }
  [[nodiscard]] constexpr SizeT capacity(this Vector const& self) noexcept {
    return self.capacity_;
  }

  template <typename Self>
  [[nodiscard]] constexpr meta::CopyCV<Self, T>*
  data(this Self&& self YACSL_LIFETIMEBOUND) noexcept {
    return memory::forward<Self>(self).data_;
  }

  template <typename Self>
  [[nodiscard]] constexpr auto&&
  operator[](this Self&& self YACSL_LIFETIMEBOUND, SizeT index) noexcept {
    return memory::forward<meta::CopyCVRef<Self&&, T>>(
        memory::forward<Self>(self).data_[static_cast<usize>(index)]);
  }

  template <typename Self>
  [[nodiscard]] constexpr auto
  slice(this Self&& self YACSL_LIFETIMEBOUND) noexcept
      -> ranges::Slice<meta::CopyCV<Self, T>, SizeT> {
    return {
        memory::forward<Self>(self).data_,
        memory::forward<Self>(self).len_,
    };
  }
  template <typename Self>
  [[nodiscard]] constexpr auto
  reversed_slice(this Self&& self YACSL_LIFETIMEBOUND) noexcept
      -> ranges::ReversedSlice<meta::CopyCV<Self, T>, SizeT> {
    return {
        memory::forward<Self>(self).data_,
        memory::forward<Self>(self).len_,
    };
  }
  template <typename Self>
  [[nodiscard]] constexpr auto
  bytes(this Self&& self YACSL_LIFETIMEBOUND) noexcept {
    return memory::forward<Self>(self).slice().bytes();
  }

  [[nodiscard]] constexpr ranges::IntegerRange<SizeT>
  indices(this Vector const& self) noexcept {
    return {0, self.len_};
  }

  template <typename Self>
  [[nodiscard]] constexpr auto&&
  first(this Self&& self YACSL_LIFETIMEBOUND) noexcept {
    return memory::forward<Self>(self)[0];
  }
  template <typename Self>
  [[nodiscard]] constexpr auto&&
  last(this Self&& self YACSL_LIFETIMEBOUND) noexcept {
    return memory::forward<Self>(self)[self.len_ - 1];
  }

  template <typename Self>
  [[nodiscard]] constexpr auto
  begin(this Self&& self YACSL_LIFETIMEBOUND) noexcept {
    return memory::forward<Self>(self).data_;
  }
  template <typename Self>
  [[nodiscard]] constexpr auto
  end(this Self&& self YACSL_LIFETIMEBOUND) noexcept {
    return memory::forward<Self>(self).data_ + memory::forward<Self>(self).len_;
  }

  template <meta::RangeOf<T> R>
  constexpr bool operator==(this Vector const& self, R const& range) {
    SizeT index = 0;
    for (auto const& value : range) {
      if (value != self.data_[index]) {
        return false;
      }
      if (++index > self.len_) {
        return false;
      }
    }
    return index == self.len_;
  }

private:
  void maybe_alloc(this Vector& self, SizeT count); // if size > N

  void free(this Vector& self);

  template <typename Copied> void copy(this Vector& self, Copied const* data);
  void                            move(this Vector& self, T* data);

  void definitely_reserve(this Vector& self, SizeT capacity);

private:
  YACSL_NO_UNIQUE_ADDRESS StackArrayStorage<T, N, SizeT> fixed_buffer_ = {};
  YACSL_NO_UNIQUE_ADDRESS A                              allocator_;

  T*    data_     = fixed_buffer_.data();
  SizeT len_      = 0;
  SizeT capacity_ = fixed_buffer_.len();
};

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
template <meta::RangeOf<T const> Range>
constexpr Vector<T, N, A, SizeT>::Vector(Range const& range, A const& allocator)
    : allocator_(allocator) {
  constexpr bool has_len = requires(Range with_size) {
    { static_cast<SizeT>(with_size.len()) };
  };
  constexpr bool has_size = requires(Range with_size) {
    { static_cast<SizeT>(with_size.size()) };
  };
  if constexpr (has_size || has_len) {
    if constexpr (has_len) {
      len_ = static_cast<SizeT>(range.len());
    } else {
      len_ = static_cast<SizeT>(range.size());
    }
    maybe_alloc(len_);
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
      for (SizeT i = 0; i < len_; ++i) {
        memory::construct_at(data_ + i, range[i]);
      }
    } else {
      auto iter = range.begin();
      for (SizeT i = 0; i < len_; ++iter, ++i) {
        memory::construct_at(data_ + i, *iter);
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
    : allocator_(allocator), len_(len) {
  maybe_alloc(len_);
  for (SizeT i = 0; i < len; ++i) {
    memory::construct_at(data_ + i);
  }
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
constexpr Vector<T, N, A, SizeT>::Vector(SizeT len, T const& value,
                                         A const& allocator)
    : allocator_(allocator), len_(len) {
  maybe_alloc(len_);
  for (SizeT i = 0; i < len; ++i) {
    memory::construct_at(data_ + i, value);
  }
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
constexpr Vector<T, N, A, SizeT>::Vector(Vector const&                other,
                                         meta::TypeIdentity<A> const& allocator)
    : allocator_(allocator), len_(other.len_) {
  maybe_alloc(len_);
  copy(other.data_);
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
constexpr Vector<T, N, A, SizeT>::Vector(Vector&& other) noexcept
    : allocator_(memory::move(other.allocator_)), len_(other.len_),
      capacity_(other.capacity_) {
  if constexpr (N > 0) {
    if (other.data_ == other.fixed_buffer_.data()) {
      move(other.data_);
      other.clear();
      other.data_     = nullptr;
      other.capacity_ = 0;
      return;
    }
  }
  data_       = other.data_;
  other.data_ = nullptr;
  other.len_ = other.capacity_ = 0;
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
constexpr Vector<T, N, A, SizeT>::Vector(
    // NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved)
    Vector&& other, meta::TypeIdentity<A> const& allocator) noexcept
    : allocator_(allocator), len_(other.len_), capacity_(other.capacity_) {
  if constexpr (N > 0) {
    if (other.data_ == other.fixed_buffer_.data()) {
      move(other.data_);
      other.clear();
      other.data_     = nullptr;
      other.capacity_ = 0;
      return;
    }
  }
  data_       = other.data_;
  other.data_ = nullptr;
  other.len_ = other.capacity_ = 0;
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
constexpr Vector<T, N, A, SizeT>&
Vector<T, N, A, SizeT>::operator=(this Vector& self YACSL_LIFETIMEBOUND,
                                  Vector const&     other) {
  if (&other == &self) [[unlikely]] {
    return self;
  }
  if (self.allocator_ == other.allocator_) {
    self.clear();
    self.allocator_ = other.allocator_;
    self.reserve(other.len_);
  } else {
    self.free();
    self.allocator_ = other.allocator_;
    self.maybe_alloc(other.len_);
  }
  self.len_ = other.len_;
  self.copy(other.data_);

  return self;
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
constexpr Vector<T, N, A, SizeT>&
Vector<T, N, A, SizeT>::operator=(this Vector& self YACSL_LIFETIMEBOUND,
                                  Vector&&          other) noexcept {
  if (self.allocator_ != other.allocator_) {
    self.free();
    self.allocator_ = memory::move(other.allocator_);
    self.len_       = other.len_;
    self.maybe_alloc(self.len_);
    self.move(other.data_);
    other.clear();
    if (N == 0 || other.data_ != other.fixed_buffer_.data()) {
      self.allocator_.deallocate({
          .data   = reinterpret_cast<u8*>(other.data_),
          .layout = {.size = other.capacity_ * sizeof(T), .align = alignof(T)},
      });
    }
  } else if (N > 0 && other.data_ == other.fixed_buffer_.data()) {
    // If other can use fixed_buffer_, than so can self so there is no need
    // for reserve(other.len_)
    self.clear();
    self.allocator_ = memory::move(other.allocator_);
    self.len_       = other.len_;
    self.move(other.data_);
    other.clear();
  } else {
    self.free();
    self.allocator_ = memory::move(other.allocator_);
    self.data_      = other.data_;
    self.len_       = other.len_;
    self.capacity_  = other.capacity_;
  }
  other.len_ = other.capacity_ = 0;
  other.data_                  = nullptr;
  return self;
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
template <typename... Args>
constexpr T& Vector<T, N, A, SizeT>::push(this Vector& self, Args&&... args) {
  if (self.len_ == self.capacity_) [[unlikely]] {
    self.definitely_reserve(static_cast<SizeT>(self.capacity_ * 2 + 1));
  }
  return *memory::construct_at(self.data_ + self.len_++,
                               memory::forward<Args>(args)...);
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
constexpr void Vector<T, N, A, SizeT>::reserve(this Vector& self,
                                               SizeT        capacity) {
  if (capacity > self.capacity_) {
    self.definitely_reserve(capacity);
  }
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
constexpr void Vector<T, N, A, SizeT>::resize(this Vector& self, SizeT count) {
  if (self.len_ >= count) {
    if constexpr (meta::TriviallyDestructible<T>) {
      self.len_ = count;
    } else {
      self.pop(count - self.len_);
    }
  } else {
    self.reserve(count);
    for (; self.len_ < count; ++self.len_) {
      memory::construct_at(self.data_ + self.len_);
    }
  }
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
void Vector<T, N, A, SizeT>::maybe_alloc(this Vector& self, SizeT count) {
  if (N == 0 || count > static_cast<SizeT>(N)) {
    self.capacity_ = count;
    self.data_ = static_cast<T*>(self.allocator_
                                     .allocate({.size = static_cast<A::SizeT>(
                                                    self.capacity_ * sizeof(T)),
                                                .align = alignof(T)})
                                     .data);
  }
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
void Vector<T, N, A, SizeT>::free(this Vector& self) {
  self.clear();
  if (N == 0 || self.data_ != self.fixed_buffer_.data()) {
    self.allocator_.deallocate({
        .data = self.data_,
        .layout =
            {
                .size  = static_cast<A::SizeT>(self.capacity_) * sizeof(T),
                .align = alignof(T),
            },
    });
  }
  self.data_     = self.fixed_buffer_.data();
  self.capacity_ = self.fixed_buffer_.len();
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
void Vector<T, N, A, SizeT>::definitely_reserve(this Vector& self,
                                                SizeT        capacity) {
  T* old_data = self.data_;
  self.data_  = reinterpret_cast<T*>(
      self.allocator_
          .allocate({.size  = static_cast<A::SizeT>(capacity) * sizeof(T),
                     .align = alignof(T)})
          .data);
  self.move(old_data);

  for (SizeT i = 0; i < self.len_; ++i) {
    old_data[i].~T();
  }

  if constexpr (N > 0) {
    if (old_data != self.fixed_buffer_.data()) {
      self.allocator_.deallocate({
          .data   = old_data,
          .layout = {.size  = static_cast<A::SizeT>(self.capacity_) * sizeof(T),
                     .align = alignof(T)},
      });
    }
  } else {
    self.allocator_.deallocate({
        .data = old_data,
        .layout =
            {
                .size  = static_cast<A::SizeT>(self.capacity_) * sizeof(T),
                .align = alignof(T),
            },
    });
  }
  self.capacity_ = capacity;
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
template <typename Copied>
void Vector<T, N, A, SizeT>::copy(this Vector& self, Copied const* data) {
  for (SizeT i = 0; i < self.len_; ++i) {
    memory::construct_at(self.data_ + i, data[i]);
  }
}

template <typename T, usize N, memory::AllocatorType A, meta::Integral SizeT>
void Vector<T, N, A, SizeT>::move(this Vector& self, T* data) {
  if constexpr (meta::TriviallyCopyable<T>) {
    if (self.len_ > 0) {
      memory::copy(ranges::Slice{data, static_cast<usize>(self.len_)},
                   self.data_);
    }
  } else {
    for (SizeT i = 0; i < self.len_; ++i) {
      memory::construct_at(self.data_ + i, memory::move(data[i]));
    }
  }
}

} // namespace yacsl::containers

#ifdef YACSL_LSP_ONLY
template class yacsl::containers::Vector<int>; // Instantiates to avoid
                                               // 'arena.hpp is unused'.
#endif
