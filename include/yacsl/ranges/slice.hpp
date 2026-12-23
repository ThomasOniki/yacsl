#pragma once

#include "yacsl/compiler/attributes.hpp"
#include "yacsl/compiler/pragmas.hpp"
#include "yacsl/meta/concepts.hpp"
#include "yacsl/meta/conditional.hpp"
#include "yacsl/meta/qualifiers.hpp"
#include "yacsl/ranges/initializer_list.hpp"
#include "yacsl/ranges/integer_range.hpp"
#include "yacsl/type_aliases.hpp"

namespace yacsl::ranges {

template <typename T, meta::Integral SizeT = usize, bool Reversed = false>
class Slice {
public:
  friend class Slice<T const, SizeT>;

  constexpr Slice() noexcept : _data(nullptr), _len(0) {}

  constexpr Slice(T* begin YACSL_LIFETIMEBOUND,
                  T* end   YACSL_LIFETIMEBOUND) noexcept
      : _data(Reversed ? end : begin), _len(static_cast<SizeT>(end - begin)) {}

  constexpr Slice(T* data YACSL_LIFETIMEBOUND, SizeT size) noexcept
      : _data(Reversed ? data + size : data), _len(size) {}

  YACSL_GCC_PRAGMA(GCC diagnostic push)
  YACSL_GCC_PRAGMA(GCC diagnostic ignored "-Winit-list-lifetime")
  constexpr Slice(
      InitializerList<meta::RemoveConst<T>> data YACSL_LIFETIMEBOUND) noexcept
    requires meta::ConstType<T>
      : _data(Reversed ? data.end() : data.begin()),
        _len(static_cast<SizeT>(data.size())) {}
  YACSL_GCC_PRAGMA(GCC diagnostic pop)

  constexpr Slice(Slice<T, SizeT, !Reversed> other) noexcept
      : _data(other.end()), _len(other.len()) {}

  // If you just use RemoveConst<T> without the Conditional and the requires
  // ConstType<T> clause is not satisfied then it deletes the copy constructor
  // instead of not defining it.
  constexpr Slice(
      Slice<meta::Conditional<meta::ConstType<T>, meta::RemoveConst<T>, void>,
            SizeT>
          mutable_slice) noexcept
    requires meta::ConstType<T>
      : _data(mutable_slice._data), _len(mutable_slice._len) {}

  constexpr Slice& operator=(
      Slice<meta::Conditional<meta::ConstType<T>, meta::RemoveConst<T>, void>,
            SizeT>
          mutable_slice) noexcept
    requires meta::ConstType<T>
  {
    _data = mutable_slice._data;
    _len  = mutable_slice._len;
    return *this;
  }

  // The memory::move and memory::forward functions are in lifetimes.hpp which
  // includes this file, so they cannot be used here.
  // NOLINTBEGIN(cppcoreguidelines-missing-std-forward)
  // NOLINTBEGIN(cppcoreguidelines-rvalue-reference-param-not-moved)
  template <typename Self>
  [[nodiscard]] constexpr meta::CopyCV<Self, T>* data(this Self&& self) noexcept
    requires(!Reversed)
  {
    return self._data;
  }
  [[nodiscard]] constexpr SizeT len(this Slice self) noexcept {
    return self._len;
  }

  template <typename Self>
  [[nodiscard]] constexpr auto&& operator[](this Self&& self,
                                            SizeT       index) noexcept {
    if (Reversed) {
      return static_cast<meta::CopyCVRef<Self&&, T>>(
          self._data[static_cast<ptrdiff>(-index - 1)]);
    }
    return static_cast<meta::CopyCVRef<Self&&, T>>(self._data[index]);
  }

  template <typename Self>
  [[nodiscard]] constexpr auto bytes(this Self&& self) noexcept {
    if constexpr (meta::ConstType<T>) {
      using Byte = meta::CopyCV<Self, u8 const>;
      return Slice<Byte, SizeT>{
          reinterpret_cast<Byte*>(self._data),
          static_cast<SizeT>(self._len * sizeof(T)),
      };
    } else {
      using Byte = meta::CopyCV<Self, u8>;
      return Slice<Byte, SizeT>{
          reinterpret_cast<Byte*>(self._data),
          static_cast<SizeT>(self._len * sizeof(T)),
      };
    }
  }

  template <typename Self>
  [[nodiscard]] constexpr auto slice(this Self&& self) noexcept
      -> Slice<meta::CopyCV<Self, T>, SizeT, false> {
    return {static_cast<Self&&>(self)._data, static_cast<Self&&>(self)._len};
  }
  template <typename Self>
  [[nodiscard]] constexpr auto reversed_slice(this Self&& self) noexcept
      -> Slice<meta::CopyCV<Self, T>, SizeT, true> {
    return {static_cast<Self&&>(self)._data, static_cast<Self&&>(self)._len};
  }

  [[nodiscard]] constexpr IntegerRange<SizeT>
  indices(this Slice self) noexcept {
    return {0, self._len};
  }

  [[nodiscard]] constexpr bool operator==(this Slice self,
                                          Slice      other) noexcept {
    if (other._len != self._len) {
      return false;
    }
    for (SizeT i = 0; i < self._len; ++i) {
      if (other._data[i] != self._data[i]) {
        return false;
      }
    }
    return true;
  }

  [[nodiscard]] constexpr T const& first(this Slice self) noexcept {
    return self._data[0];
  }
  [[nodiscard]] constexpr T const& last(this Slice self) noexcept {
    return self._data[self._len - 1];
  }
  [[nodiscard]] constexpr Slice first_n(this Slice self, SizeT count) noexcept {
    return {self._data, count};
  }
  [[nodiscard]] constexpr Slice last_n(this Slice self, SizeT count) noexcept {
    return {self.end() - count, count};
  }

  template <typename Self>
  [[nodiscard]] constexpr meta::CopyCV<Self, T>*
  begin(this Self&& self) noexcept
    requires(!Reversed)
  {
    return self._data;
  }
  template <typename Self>
  [[nodiscard]] constexpr meta::CopyCV<Self, T>* end(this Self&& self) noexcept
    requires(!Reversed)
  {
    return self._data + self._len;
  }

  template <typename Self>
  [[nodiscard]] constexpr auto begin(this Self&& self) noexcept
    requires Reversed
  {
    return ReverseIterator<meta::CopyCVRef<Self&&, T>>(self._data + self._len);
  }
  template <typename Self>
  [[nodiscard]] constexpr auto end(this Self&& self) noexcept
    requires Reversed
  {
    return ReverseIterator<meta::CopyCVRef<Self&&, T>>(self._data);
  }

  [[nodiscard]] constexpr bool starts_with(this Slice self,
                                           Slice      prefix) noexcept {
    return self._len >= prefix._len && self.first_n(prefix._len) == prefix;
  }
  [[nodiscard]] constexpr bool ends_with(this Slice self,
                                         Slice      prefix) noexcept {
    return self._len >= prefix._len && self.last_n(prefix._len) == prefix;
  }

  [[nodiscard]] constexpr Slice without_prefix(this Slice self,
                                               SizeT      len) noexcept {
    return {self._data + len, static_cast<SizeT>(self._len - len)};
  }
  [[nodiscard]] constexpr Slice without_suffix(this Slice self,
                                               SizeT      len) noexcept {
    return {self._data, static_cast<SizeT>(self._len - len)};
  }

  constexpr Slice remove_prefix(this Slice& self, SizeT len) noexcept {
    self._data += len;
    self._len -= len;
    return {self._data - len, len};
  }
  constexpr Slice remove_suffix(this Slice& self, SizeT len) noexcept {
    self._len -= len;
    return {self.end(), len};
  }

  constexpr bool remove_prefix(this Slice& self, Slice prefix) noexcept {
    if (self.starts_with(prefix)) {
      self.remove_prefix(prefix._len);
      return true;
    }
    return false;
  }
  constexpr bool remove_suffix(this Slice& self, Slice suffix) noexcept {
    if (self.ends_with(suffix)) {
      self.remove_suffix(suffix._len);
      return true;
    }
    return false;
  }

  constexpr T remove_first(this Slice& self) noexcept {
    self._len -= 1;
    return *self._data++;
  }
  constexpr T remove_last(this Slice& self) noexcept {
    return self._data[--self._len];
  }

private:
  template <typename Ref> class ReverseIterator {
  public:
    explicit constexpr ReverseIterator(T* ptr) noexcept : _ptr(ptr) {}

    constexpr bool operator==(this ReverseIterator self,
                              ReverseIterator      other) noexcept = default;

    constexpr auto&& operator*(this ReverseIterator self) noexcept {
      return static_cast<Ref>(self._ptr[-1]);
    }

    template <typename Self>
    constexpr auto&& operator++(this Self&& self) noexcept {
      --self._ptr;
      return static_cast<Self&&>(self);
    }
    template <meta::MutableType Self>
    constexpr auto operator++(this Self&& self,
                              int /*postfix placeholder*/) noexcept {
      return ReverseIterator(self._ptr--);
    }

    template <meta::MutableType Self>
    constexpr auto&& operator--(this Self&& self) noexcept {
      ++self._ptr;
      return static_cast<Self&&>(self);
    }
    template <meta::MutableType Self>
    constexpr auto operator--(this Self&& self,
                              int /*postfix placeholder*/) noexcept {
      return ReverseIterator(self._ptr++);
    }

  private:
    T* _ptr;
  };

private:
  T*    _data;
  SizeT _len;
};

// NOLINTEND(cppcoreguidelines-rvalue-reference-param-not-moved)
// NOLINTEND(cppcoreguidelines-missing-std-forward)

template <typename T, meta::Integral SizeT = usize>
using ReversedSlice = Slice<T, SizeT, true>;

} // namespace yacsl::ranges
