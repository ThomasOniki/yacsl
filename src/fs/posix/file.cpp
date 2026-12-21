#ifndef _WIN32

#include "yacsl/fs/file.hpp"

#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "yacsl/containers/error.hpp"
#include "yacsl/debug/panic.hpp"
#include "yacsl/math/arithmetic.hpp"
#include "yacsl/meta/limits.hpp"
#include "yacsl/os/posix/errno.hpp"
#include "yacsl/ranges/slice.hpp"
#include "yacsl/ranges/string_view.hpp"
#include "yacsl/type_aliases.hpp"
#include "yacsl/utils/nil.hpp"

namespace yacsl::fs {

void File::close(this File& self) noexcept {
  if (self._handle != NIL_HANDLE) {
    os::posix::try_unix(::close(self._handle));
    self._handle = NIL_HANDLE;
  }
}

File File::open_stdin() noexcept { return STDIN_FILENO; }
File File::open_stdout() noexcept { return STDOUT_FILENO; }
File File::open_stderr() noexcept { return STDERR_FILENO; }

// NOLINTBEGIN(readability-make-member-function-const)
usize File::write(this File& self, ranges::Slice<u8 const> data) noexcept {
  // regular write(2) works on non-files (eg stdout) but pwrite(2) does not.
  auto result = self._has_seeked
                    ? ::pwrite(self._handle, data.data(), data.len(),
                               static_cast<off_t>(self._cursor_pos))
                    : ::write(self._handle, data.data(), data.len());
  if (static_cast<usize>(result) != data.len()) [[unlikely]] {
    if (self._has_seeked) {
      debug::panic("pwrite({}, {}, {}, {}) returned {}!\nerrno: {}",
                   self._handle, data.data(), data.len(), self._cursor_pos,
                   result, os::posix::errno_str());
    }
    debug::panic("write({}, {}, {}) returned {}!\nerrno: {}", self._handle,
                 data.data(), data.len(), result, os::posix::errno_str());
  }
  self._cursor_pos += data.len();
  self._size = math::max(self._size, self._cursor_pos);
  return static_cast<usize>(result);
}

usize File::read(this File& self, ranges::Slice<u8> buffer) noexcept {
  // regular read(2) works on non-files (eg stdin) but pread(2) does not.
  ssize_t result = self._has_seeked
                       ? os::posix::try_unix(
                             ::pread(self._handle, buffer.data(), buffer.len(),
                                     static_cast<off_t>(self._cursor_pos)))
                       : os::posix::try_unix(
                             ::read(self._handle, buffer.data(), buffer.len()));
  if (static_cast<usize>(result) != buffer.len()) [[unlikely]] {
    if (self._has_seeked) {
      debug::panic("pread({}, {}, {}, {}) returned {}!\nerrno: {}",
                   self._handle, buffer.data(), buffer.len(), self._cursor_pos,
                   result, os::posix::errno_str());
    }
    debug::panic("read({}, {}, {}) returned {}!\nerrno: {}", self._handle,
                 buffer.data(), buffer.len(), result, os::posix::errno_str());
  }
  self._cursor_pos += buffer.len();
  return static_cast<usize>(result);
}

// NOLINTEND(readability-make-member-function-const)

usize File::size(this File const& self) noexcept {
  if (self._size == meta::Limits<usize>::MAX) {
    struct stat statbuf = {};
    os::posix::try_unix(fstat(self._handle, &statbuf));
    self._size = static_cast<usize>(statbuf.st_size);
  }
  return self._size;
}

bool File::is_tty(this File const& self) noexcept {
  if (self._is_tty == IsTtyFlag::NotComputed) {
    self._is_tty = static_cast<IsTtyFlag>(isatty(self._handle));
  }
  return static_cast<bool>(self._is_tty);
}

[[nodiscard]] containers::Error<OpenError> File::access(Path const& path,
                                                        AccessFlags flags) {
  unsigned int mode = 0;
  if (static_cast<u8>(flags & AccessFlags::Read) > 0) {
    mode |= R_OK;
  }
  if (static_cast<u8>(flags & AccessFlags::Write) > 0) {
    mode |= W_OK;
  }
  if (static_cast<u8>(flags & AccessFlags::Execute) > 0) {
    mode |= X_OK;
  }
  if (::access(path.c_str(), static_cast<int>(mode)) == 0) {
    return utils::NIL;
  }
  switch (errno) {
  case ENOENT:
    return OpenError::NotFound;
  case EACCES:
    return OpenError::PermissionDenied;
  default:
    debug::panic("access() failed: {}", os::posix::errno_str());
  }
}

} // namespace yacsl::fs

#endif
