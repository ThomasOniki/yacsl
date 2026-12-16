#pragma once

#include "yacsl/compiler/export.hpp"
#include "yacsl/containers/error.hpp"
#include "yacsl/containers/result.hpp"
#include "yacsl/containers/string.hpp"
#include "yacsl/containers/vector.hpp"
#include "yacsl/fs/common.hpp"
#include "yacsl/meta/limits.hpp"
#include "yacsl/meta/qualifiers.hpp"
#include "yacsl/ranges/slice.hpp"
#include "yacsl/type_aliases.hpp"

namespace yacsl::fs {

class File {
public:
  [[nodiscard]] static containers::Result<File, OpenError>
  open(char const* path, OpenFlags flags) noexcept {
    auto result = open_handle(path, flags);
    if (result.is_error()) [[unlikely]] {
      return result.error_unchecked();
    }
    File opened;
    opened.handle_ = result.value_unchecked();
    return opened;
  }
  [[nodiscard]] static containers::Result<File, OpenError>
  open(containers::String path, OpenFlags flags) noexcept {
    return open(path.c_str(), flags);
  }

  // This doesn't duplicate the standard streams, it just sets handle_ to the
  // sentinel values for the standard handles.
  [[nodiscard]] static File open_stdin() noexcept YACSL_API;
  [[nodiscard]] static File open_stdout() noexcept YACSL_API;
  [[nodiscard]] static File open_stderr() noexcept YACSL_API;

  [[nodiscard]] static containers::Error<OpenError> access(char const* path,
                                                           AccessFlags flags);
  [[nodiscard]] static containers::Error<OpenError>
  access(containers::String path, AccessFlags flags) {
    return access(path.c_str(), flags);
  }

  constexpr File() noexcept = default;
  ~File() noexcept { close(); }

  File(File const&) = delete;
  File(File&& other) noexcept
      : handle_(other.handle_), cursor_pos_(other.cursor_pos_),
        is_tty_(other.is_tty_) {
    other.handle_ = NIL_HANDLE;
  }

  File& operator=(File const&) = delete;

  File& operator=(this File& self YACSL_LIFETIMEBOUND, File&& other) noexcept {
    self.close();
    self.handle_     = other.handle_;
    self.cursor_pos_ = other.cursor_pos_;
    self.is_tty_     = other.is_tty_;
    other.handle_    = NIL_HANDLE;
    return self;
  }

  usize write(this File& self, ranges::Slice<u8 const> data) noexcept YACSL_API;
  usize read(this File& self, ranges::Slice<u8> buffer) noexcept YACSL_API;

  template <meta::MutableType Self>
  containers::Vector<u8> read(this Self&& self, usize len) {
    auto buf = containers::Vector<u8>(len);
    self.read(buf.slice());
    return buf;
  }
  template <meta::MutableType Self>
  containers::Vector<u8> read(this Self&& self) {
    return self.read(self.size());
  }

  [[nodiscard]] usize get_cursor(this File const& self) noexcept {
    return self.cursor_pos_;
  }

  [[nodiscard]] usize size(this File const& self) noexcept YACSL_API;
  void                invalidate_size_cache(this File& self) noexcept {
    self.size_ = meta::Limits<usize>::MAX;
  }

  [[nodiscard]] bool is_tty(this File const& self) noexcept YACSL_API;
  void               invalidate_is_tty_cache(this File& self) noexcept {
    self.is_tty_ = IsTtyFlag::NotComputed;
  }

  void seek(this File& self, usize pos) noexcept {
    self.has_seeked_ = true;
    self.cursor_pos_ = pos;
  }

  [[nodiscard]] constexpr Handle handle(this File const& self) noexcept {
    return self.handle_;
  }

private:
  void close(this File& self) noexcept YACSL_API;

private:
  Handle handle_     = NIL_HANDLE;
  usize  cursor_pos_ = 0;
  bool   has_seeked_ = false;

  mutable usize size_ = meta::Limits<usize>::MAX;

  enum class IsTtyFlag : u8 {
    False       = 0,
    True        = 1,
    NotComputed = 255,
  };
  mutable IsTtyFlag is_tty_ = IsTtyFlag::NotComputed;
};

} // namespace yacsl::fs
