#ifndef _WIN32

#include "yacsl/fs/common.hpp"

#include <fcntl.h>
#include <errno.h>

#include "yacsl/containers/result.hpp"
#include "yacsl/debug/panic.hpp"
#include "yacsl/os/posix/errno.hpp"
#include "yacsl/os/posix/oflag.hpp"
#include "yacsl/ranges/string_view.hpp"

namespace yacsl::fs {

containers::Result<Handle, OpenError> open_handle(Path const& path,
                                                  OpenFlags   flags) noexcept {
  int handle = ::open(path.c_str(), os::posix::to_oflag(flags), 0644);
  if (handle == -1) [[unlikely]] {
    switch (errno) {
    case ENOENT:
      return OpenError::NotFound;
    case EEXIST:
      return OpenError::AlreadyExists;
    case EACCES:
      return OpenError::PermissionDenied;
    default:
      debug::panic("::open() failed: {}", os::posix::errno_str());
    }
  }
  return handle;
}

} // namespace yacsl::fs

#endif
