#pragma once

#include <string.h>

#include "yacsl/meta/concepts.hpp"
#include "yacsl/meta/same_as.hpp"
#include "yacsl/ranges/slice.hpp"
#include "yacsl/type_aliases.hpp"

namespace yacsl::ranges {

template <meta::Character T, meta::Integral SizeT = usize>
class GenericStringView {
public:
  constexpr GenericStringView() = default;
  constexpr GenericStringView(T const* data YACSL_LIFETIMEBOUND, SizeT size)
      : _data(data), _len(size) {}

  constexpr GenericStringView(T const* cstr YACSL_LIFETIMEBOUND) : _data(cstr) {
    if constexpr (meta::SameAs<char, T>) {
      if !consteval {
        _len = static_cast<SizeT>(strlen(cstr));
        return;
      }
    }
    SizeT len = 0;
    while (cstr[len] != '\0') {
      ++len;
    }
    _len = len;
  }

  constexpr GenericStringView(T const* begin YACSL_LIFETIMEBOUND,
                              T const* end   YACSL_LIFETIMEBOUND)
      : _data(begin), _len(static_cast<SizeT>(end - begin)) {}

  [[nodiscard]] constexpr T const* data(this GenericStringView self) noexcept {
    return self._data;
  }
  [[nodiscard]] constexpr SizeT len(this GenericStringView self) noexcept {
    return self._len;
  }

  [[nodiscard]] constexpr T const& operator[](this GenericStringView self,
                                              SizeT index) noexcept {
    return self._data[index];
  }

  [[nodiscard]] constexpr Slice<T const, SizeT>
  slice(this GenericStringView self) noexcept {
    return {self._data, self._len};
  }
  [[nodiscard]] constexpr ReversedSlice<T const, SizeT>
  reversed_slice(this GenericStringView self) noexcept {
    return {self._data, self._len};
  }
  [[nodiscard]] constexpr Slice<u8 const, SizeT>
  bytes(this GenericStringView self) noexcept {
    return {
        reinterpret_cast<u8 const*>(self._data),
        static_cast<SizeT>(self._len * sizeof(T)),
    };
  }

  [[nodiscard]] constexpr T const& first(this GenericStringView self) noexcept {
    return self._data[0];
  }
  [[nodiscard]] constexpr T const& last(this GenericStringView self) noexcept {
    return self._data[self._len - 1];
  }
  [[nodiscard]] constexpr GenericStringView
  subview(this GenericStringView self, SizeT start, SizeT len) noexcept {
    return {self._data + start, len};
  }
  [[nodiscard]] constexpr GenericStringView first_n(this GenericStringView self,
                                                    SizeT count) noexcept {
    return {self._data, count};
  }
  [[nodiscard]] constexpr GenericStringView last_n(this GenericStringView self,
                                                   SizeT count) noexcept {
    return {self._data + self._len - count, count};
  }

  [[nodiscard]] constexpr T const* begin(this GenericStringView self) noexcept {
    return self._data;
  }
  [[nodiscard]] constexpr T const* end(this GenericStringView self) noexcept {
    return self._data + self._len;
  }

  [[nodiscard]] constexpr bool operator==(this GenericStringView self,
                                          GenericStringView other) noexcept {
    if (self._len != other._len) {
      return false;
    }
    if consteval {
      for (size_t i = 0; i < self._len; ++i) {
        if (other[i] != self._data[i]) {
          return false;
        }
      }
      return true;
    }
    return memcmp(self._data, other._data, self._len) == 0;
  }

  [[nodiscard]] constexpr bool starts_with(this GenericStringView self,
                                           GenericStringView prefix) noexcept {
    return self._len >= prefix._len && self.first_n(prefix._len) == prefix;
  }
  [[nodiscard]] constexpr bool ends_with(this GenericStringView self,
                                         GenericStringView prefix) noexcept {
    return self._len >= prefix._len && self.last_n(prefix._len) == prefix;
  }

  [[nodiscard]] constexpr GenericStringView
  without_prefix(this GenericStringView self, SizeT len) noexcept {
    return {self._data + len, self._len - len};
  }
  [[nodiscard]] constexpr GenericStringView
  without_suffix(this GenericStringView self, SizeT len) noexcept {
    return {self._data, self._len - len};
  }

  [[nodiscard]] constexpr GenericStringView
  without_leading_whitespace(this GenericStringView self) noexcept {
    GenericStringView ret = self;
    ret.remove_leading_whitespace();
    return ret;
  }
  [[nodiscard]] constexpr GenericStringView
  without_trailing_whitespace(this GenericStringView self) noexcept {
    GenericStringView ret = self;
    ret.remove_trailing_whitespace();
    return ret;
  }

  constexpr GenericStringView remove_prefix(this GenericStringView& self,
                                            SizeT len) noexcept {
    self._data += len;
    self._len -= len;
    return {self._data - len, len};
  }
  constexpr GenericStringView remove_suffix(this GenericStringView& self,
                                            SizeT len) noexcept {
    self._len -= len;
    return {self.end(), len};
  }

  [[nodiscard]] constexpr bool contains(this GenericStringView self,
                                        GenericStringView      other) noexcept {
    if (other._len > self._len) {
      return false;
    }
    for (SizeT i = 0; i <= self._len - other._len; ++i) {
      if (self.subview(i, other._len) == other) {
        return true;
      }
    }
    return false;
  }

  [[nodiscard]] constexpr bool contains(this GenericStringView self,
                                        T                      chr) noexcept {
    return self.contains({&chr, 1});
  }

  constexpr GenericStringView
  remove_leading_chars_in_set(this GenericStringView& self,
                              GenericStringView       set) noexcept {
    SizeT removed = 0;
    while (self.len() > 0 && set.contains(self.first())) {
      self.remove_prefix(1);
      ++removed;
    }
    return {self._data - removed, removed};
  }

  constexpr GenericStringView
  remove_trailing_chars_in_set(this GenericStringView& self,
                               GenericStringView       set) noexcept {
    SizeT removed = 0;
    while (self.len() > 0 && set.contains(self.last())) {
      self.remove_suffix(1);
      ++removed;
    }
    return {self._data - removed, removed};
  }

  constexpr GenericStringView
  remove_leading_whitespace(this GenericStringView& self) noexcept {
    char const* old_begin = self._data;
    while (self.len() > 0 && (self.first() == ' ' || self.first() == '\t' ||
                              self.first() == '\v' || self.first() == '\n' ||
                              self.first() == '\r' || self.first() == '\f')) {
      self.remove_prefix(1);
    }
    return {old_begin, self._data};
  }

  constexpr GenericStringView
  remove_trailing_whitespace(this GenericStringView& self) noexcept {
    char const* old_begin = self._data;
    while (self.len() > 0 && (self.last() == ' ' || self.last() == '\t' ||
                              self.last() == '\v' || self.last() == '\n' ||
                              self.last() == '\r' || self.last() == '\f')) {
      self.remove_suffix(1);
    }
    return {old_begin, self._data};
  }

  constexpr bool remove_prefix(this GenericStringView& self,
                               GenericStringView       prefix) noexcept {
    if (self.starts_with(prefix)) {
      self.remove_prefix(prefix._len);
      return true;
    }
    return false;
  }
  constexpr bool remove_suffix(this GenericStringView& self,
                               GenericStringView       suffix) noexcept {
    if (self.ends_with(suffix)) {
      self.remove_suffix(suffix._len);
      return true;
    }
    return false;
  }

  constexpr T remove_first(this GenericStringView& self) noexcept {
    self._len -= 1;
    return *self._data++;
  }
  constexpr T remove_last(this GenericStringView& self) noexcept {
    return self._data[--self._len];
  }

private:
  T const* _data = nullptr;
  SizeT    _len  = 0;
};

template <meta::Character T, meta::Integral SizeT>
GenericStringView(T const*, SizeT) -> GenericStringView<T, SizeT>;
template <meta::Character T>
GenericStringView(T const*) -> GenericStringView<T, usize>;
template <meta::Character T>
GenericStringView(T const*, T const*) -> GenericStringView<T, usize>;

using StringView = GenericStringView<char>;

constexpr GenericStringView<char>
operator""_sv(char const* cstr YACSL_LIFETIMEBOUND, usize len) {
  return {cstr, len};
}
constexpr GenericStringView<wchar_t>
operator""_sv(wchar_t const* cstr YACSL_LIFETIMEBOUND, usize len) {
  return {cstr, len};
}
constexpr GenericStringView<char8_t>
operator""_sv(char8_t const* cstr YACSL_LIFETIMEBOUND, usize len) {
  return {cstr, len};
}
constexpr GenericStringView<char16_t>
operator""_sv(char16_t const* cstr YACSL_LIFETIMEBOUND, usize len) {
  return {cstr, len};
}
constexpr GenericStringView<char32_t>
operator""_sv(char32_t const* cstr YACSL_LIFETIMEBOUND, usize len) {
  return {cstr, len};
}

} // namespace yacsl::ranges
