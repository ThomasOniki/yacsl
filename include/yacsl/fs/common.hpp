#pragma once

#include "yacsl/compiler/export.hpp"
#include "yacsl/containers/result.hpp"
#include "yacsl/containers/string.hpp"
#include "yacsl/type_aliases.hpp"

namespace yacsl::fs {

enum class OpenFlags : u8 {
  None        = 0,
  Read        = 1 << 0,
  Write       = 1 << 1,
  Truncate    = 1 << 2,
  Create      = 1 << 3,
  Exclusive   = 1 << 4,
  Inheritable = 1 << 5,
};
enum class OpenError : u8 {
  None,
  NotFound,
  AlreadyExists,
  PermissionDenied,
};
enum class AccessFlags : u8 {
  Read    = 1 << 0,
  Write   = 1 << 1,
  Execute = 1 << 2,
};

#ifdef _WIN32
using Handle                       = void*;
static constexpr Handle NIL_HANDLE = nullptr;
#else
using Handle                       = int;
static constexpr Handle NIL_HANDLE = -1;
#endif

containers::Result<Handle, OpenError>
open_handle(char const* path, OpenFlags flags) noexcept YACSL_API;

inline containers::Result<Handle, OpenError>
open_handle(containers::String path, OpenFlags flags) noexcept {
  return open_handle(path.c_str(), flags);
}

constexpr OpenFlags operator|(OpenFlags lhs, OpenFlags rhs) noexcept {
  return OpenFlags(
      static_cast<u8>(static_cast<u8>(lhs) | static_cast<u8>(rhs)));
}
constexpr OpenFlags operator&(OpenFlags lhs, OpenFlags rhs) noexcept {
  return OpenFlags(
      static_cast<u8>(static_cast<u8>(lhs) & static_cast<u8>(rhs)));
}
constexpr OpenFlags operator~(OpenFlags flags) noexcept {
  return OpenFlags(~static_cast<u8>(flags));
}

constexpr AccessFlags operator|(AccessFlags lhs, AccessFlags rhs) noexcept {
  return AccessFlags(
      static_cast<u8>(static_cast<u8>(lhs) | static_cast<u8>(rhs)));
}
constexpr AccessFlags operator&(AccessFlags lhs, AccessFlags rhs) noexcept {
  return AccessFlags(
      static_cast<u8>(static_cast<u8>(lhs) & static_cast<u8>(rhs)));
}
constexpr AccessFlags operator~(AccessFlags flags) noexcept {
  return AccessFlags(~static_cast<u8>(flags));
}

constexpr bool strip_open_flag(OpenFlags* flags, OpenFlags flag) noexcept {
  OpenFlags stripped = *flags & ~flag;
  if (stripped != *flags) {
    *flags = stripped;
    return true;
  }
  return false;
}

} // namespace yacsl::fs
