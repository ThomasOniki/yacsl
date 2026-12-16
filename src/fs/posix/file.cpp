#ifndef _WIN32

#include "yacsl/fs/file.hpp"
#include "yacsl/containers/error.hpp"
#include "yacsl/containers/result.hpp"
#include "yacsl/debug/panic.hpp"
#include "yacsl/math/arithmetic.hpp"
#include "yacsl/meta/limits.hpp"
#include "yacsl/os/posix/errno.hpp"
#include "yacsl/os/posix/oflag.hpp"
#include "yacsl/ranges/slice.hpp"
#include "yacsl/type_aliases.hpp"
#include "yacsl/utils/nil.hpp"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

namespace yacsl::fs {

containers::Result<File::Handle, File::OpenError>
File::open_handle(char const* path, File::OpenFlags flags) noexcept {
  int handle = ::open(path, os::posix::to_oflag(flags), 0644);
  if (handle == -1) [[unlikely]] {
    switch (errno) {
    case ENOENT:
      return File::OpenError::NotFound;
    case EEXIST:
      return File::OpenError::AlreadyExists;
    case EACCES:
      return File::OpenError::PermissionDenied;
    default:
      debug::panic("::open() failed: {}", os::posix::errno_str());
    }
  }
  return handle;
}

void File::close(this File& self) noexcept {
  if (self.handle_ != NIL_HANDLE) {
    os::posix::try_unix(::close(self.handle_));
    self.handle_ = NIL_HANDLE;
  }
}

File File::open_stdin() noexcept {
  File opened;
  opened.handle_ = STDIN_FILENO;
  return opened;
}
File File::open_stdout() noexcept {
  File opened;
  opened.handle_ = STDOUT_FILENO;
  return opened;
}
File File::open_stderr() noexcept {
  File opened;
  opened.handle_ = STDERR_FILENO;
  return opened;
}

// NOLINTBEGIN(readability-make-member-function-const)
usize File::write(this File& self, ranges::Slice<u8 const> data) noexcept {
  // regular write(2) works on non-files (eg stdout) but pwrite(2) does not.
  auto result = self.has_seeked_
                    ? ::pwrite(self.handle_, data.data(), data.len(),
                               static_cast<off_t>(self.cursor_pos_))
                    : ::write(self.handle_, data.data(), data.len());
  if (static_cast<usize>(result) != data.len()) [[unlikely]] {
    if (self.has_seeked_) {
      debug::panic("pwrite({}, {}, {}, {}) returned {}!\nerrno: {}",
                   self.handle_, data.data(), data.len(), self.cursor_pos_,
                   result, os::posix::errno_str());
    }
    debug::panic("write({}, {}, {}) returned {}!\nerrno: {}", self.handle_,
                 data.data(), data.len(), result, os::posix::errno_str());
  }
  self.cursor_pos_ += data.len();
  self.size_ = math::max(self.size_, self.cursor_pos_);
  return static_cast<usize>(result);
}

usize File::read(this File& self, ranges::Slice<u8> buffer) noexcept {
  // regular read(2) works on non-files (eg stdin) but pread(2) does not.
  ssize_t result = self.has_seeked_
                       ? os::posix::try_unix(
                             ::pread(self.handle_, buffer.data(), buffer.len(),
                                     static_cast<off_t>(self.cursor_pos_)))
                       : os::posix::try_unix(
                             ::read(self.handle_, buffer.data(), buffer.len()));
  if (static_cast<usize>(result) != buffer.len()) [[unlikely]] {
    if (self.has_seeked_) {
      debug::panic("pread({}, {}, {}, {}) returned {}!\nerrno: {}",
                   self.handle_, buffer.data(), buffer.len(), self.cursor_pos_,
                   result, os::posix::errno_str());
    }
    debug::panic("read({}, {}, {}) returned {}!\nerrno: {}", self.handle_,
                 buffer.data(), buffer.len(), result, os::posix::errno_str());
  }
  self.cursor_pos_ += buffer.len();
  return static_cast<usize>(result);
}

// NOLINTEND(readability-make-member-function-const)

usize File::size(this File const& self) noexcept {
  if (self.size_ == meta::Limits<usize>::MAX) {
    struct stat statbuf = {};
    os::posix::try_unix(fstat(self.handle_, &statbuf));
    self.size_ = static_cast<usize>(statbuf.st_size);
  }
  return self.size_;
}

bool File::is_tty(this File const& self) noexcept {
  if (self.is_tty_ == IsTtyFlag::NotComputed) {
    self.is_tty_ = static_cast<IsTtyFlag>(isatty(self.handle_));
  }
  return static_cast<bool>(self.is_tty_);
}

[[nodiscard]] containers::Error<File::OpenError>
File::access(char const* path, AccessFlags flags) {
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
  if (::access(path, static_cast<int>(mode)) == 0) {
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
