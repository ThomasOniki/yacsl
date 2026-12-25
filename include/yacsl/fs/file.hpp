#pragma once

#include "yacsl/compiler/attributes.hpp"
#include "yacsl/compiler/export.hpp"
#include "yacsl/containers/error.hpp"
#include "yacsl/containers/result.hpp"
#include "yacsl/containers/vector.hpp"
#include "yacsl/fs/common.hpp"
#include "yacsl/fs/path.hpp"
#include "yacsl/meta/limits.hpp"
#include "yacsl/meta/qualifiers.hpp"
#include "yacsl/ranges/slice.hpp"
#include "yacsl/type_aliases.hpp"

namespace yacsl::fs {

class File {
public:
  [[nodiscard]] static containers::Result<File, OpenError>
  open(Path const& path, OpenFlags flags) noexcept {
    return open_handle(path, flags).transform([](Handle handle) {
      return File(handle);
    });
  }

  // This doesn't duplicate the standard streams, it just sets _handle to the
  // sentinel values for the standard handles.
  [[nodiscard]] static File open_stdin() noexcept YACSL_API;
  [[nodiscard]] static File open_stdout() noexcept YACSL_API;
  [[nodiscard]] static File open_stderr() noexcept YACSL_API;

  [[nodiscard]] static containers::Error<OpenError> access(Path const& path,
                                                           AccessFlags flags);

  constexpr File(Handle handle = NIL_HANDLE) noexcept : _handle(handle) {}
  ~File() noexcept { close(); }

  File(File const&) = delete;
  File(File&& other) noexcept
      : _handle(other._handle), _cursor_pos(other._cursor_pos),
        _is_tty(other._is_tty) {
    other._handle = NIL_HANDLE;
  }

  File& operator=(File const&) = delete;

  File& operator=(this File& self YACSL_LIFETIMEBOUND, File&& other) noexcept {
    self.close();
    self._handle     = other._handle;
    self._cursor_pos = other._cursor_pos;
    self._is_tty     = other._is_tty;
    other._handle    = NIL_HANDLE;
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

  template <meta::MutableType Self>
  containers::String read_chars(this Self&& self, usize len) {
    containers::String buf;
    buf.resize(len);
    self.read(buf.bytes());
    return buf;
  }
  template <meta::MutableType Self>
  containers::String read_chars(this Self&& self) {
    return self.read_chars(self.size());
  }

  [[nodiscard]] usize get_cursor(this File const& self) noexcept {
    return self._cursor_pos;
  }

  [[nodiscard]] usize size(this File const& self) noexcept YACSL_API;
  void                invalidate_size_cache(this File& self) noexcept {
    self._size = meta::Limits<usize>::MAX;
  }

  [[nodiscard]] bool is_tty(this File const& self) noexcept YACSL_API;
  void               invalidate_is_tty_cache(this File& self) noexcept {
    self._is_tty = IsTtyFlag::NotComputed;
  }

  void seek(this File& self, usize pos) noexcept {
    self._has_seeked = true;
    self._cursor_pos = pos;
  }

  [[nodiscard]] constexpr Handle handle(this File const& self) noexcept {
    return self._handle;
  }

private:
  void close(this File& self) noexcept YACSL_API;

private:
  Handle _handle     = NIL_HANDLE;
  usize  _cursor_pos = 0;
  bool   _has_seeked = false;

  mutable usize _size = meta::Limits<usize>::MAX;

  enum class IsTtyFlag : u8 {
    False       = 0,
    True        = 1,
    NotComputed = 255,
  };
  mutable IsTtyFlag _is_tty = IsTtyFlag::NotComputed;
};

} // namespace yacsl::fs
