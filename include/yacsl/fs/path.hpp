#pragma once

#include "yacsl/memory/arena.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/ranges/slice.hpp"
#include "yacsl/ranges/string_view.hpp"
#include "yacsl/type_aliases.hpp"

namespace yacsl::fs {

class Path {
public:
  constexpr Path() noexcept  = default;
  constexpr ~Path() noexcept = default;

  constexpr Path(char const* cstr) noexcept : _ptr(const_cast<char*>(cstr)) {
    while (cstr[_len] != '\0') {
      ++_len;
    }
  }
  constexpr Path(char const* ptr, u32 len) noexcept : _len(len) {
    reserve(len + 1);
    memory::copy({ptr, len}, _ptr);
    _ptr[len] = '\0';
  }
  constexpr Path(char const* begin, char const* end) noexcept
      : Path(begin, static_cast<u32>(end - begin)) {}

  constexpr Path(Path&& other) noexcept { *this = memory::move(other); }
  constexpr Path(Path const& other) noexcept { *this = other; }

  constexpr Path& operator=(this Path& self, Path&& other) noexcept {
    self._ptr  = other._ptr;
    self._len  = other._len;
    self._cap  = other._cap;
    other._ptr = nullptr;
    other._len = 0;
    other._cap = 0;
    return self;
  }
  constexpr Path& operator=(this Path& self, Path const& other) noexcept {
    self._len = other._len;
    if (other._cap > 0) {
      self.reserve(other._cap);
      memory::copy(other.slice(), self._ptr);
    } else {
      self._ptr = other._ptr;
    }
    return self;
  }

  constexpr Path& operator/=(this Path& self, Path other) noexcept {
    if (other._len > 0 && other._ptr[0] == '/') {
      return self = memory::move(other);
    }
    if (self._ptr[self._len - 1] == '/') {
      --self._len;
    }
    self.reserve(self._len + other._len + 1);
    memory::copy(other.slice(), self._ptr + self._len);
    self._len += other._len;
    self._ptr[self._len] = '\0';
    return self;
  }

  template <typename Self>
  constexpr Path operator/(this Self&& self, Path rhs) noexcept {
    Path lhs = memory::forward<Self>(self);
    return lhs /= rhs;
  }

  constexpr char const* c_str(this Path const& self) noexcept {
    return self._ptr;
  }
  constexpr auto len(this Path const& self) noexcept { return self._len; }

  constexpr ranges::StringView view(this Path const& self) noexcept {
    return {self._ptr, self._len};
  }
  constexpr ranges::Slice<char const> slice(this Path const& self) noexcept {
    return {self._ptr, self._len};
  }

  template <typename Self> constexpr Path extension(this Self&& self) noexcept {
    Path ret = memory::forward<Self>(self);
    for (u32 i = ret._len; i > 0; --i) {
      if (ret._ptr[i - 1] == '.') {
        ret._ptr += i;
        ret._len -= i;
        break;
      }
      if (ret._ptr[i - 1] == '/') {
        break;
      }
    }
    return ret;
  }

  constexpr Path& reserve(this Path& self, u32 cap) noexcept {
    if (self._cap < cap) {
      self._cap = cap + 16;
      self._ptr =
          memory::MainArenaAllocator::INSTANCE.push_array<char>(cap + 16)
              .data();
    }
    return self;
  }

  constexpr bool operator==(this Path const& self, Path const& other) noexcept {
    if (self._len != other._len) {
      return false;
    }
    for (u32 i = 0; i < self._len; ++i) {
      if (self._ptr[i] != other._ptr[i]) {
        return false;
      }
    }
    return true;
  }

private:
  char* _ptr = nullptr;
  u32   _len = 0;
  u32   _cap = 0;
};

} // namespace yacsl::fs
