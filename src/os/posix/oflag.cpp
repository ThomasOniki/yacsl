#ifndef _WIN32

#include "yacsl/os/posix/oflag.hpp"
#include "yacsl/fs/common.hpp"
#include <fcntl.h>

namespace yacsl::os::posix {

int to_oflag(fs::OpenFlags flags) noexcept {
  unsigned int ret = 0;

  if (fs::strip_open_flag(&flags, fs::OpenFlags::Truncate)) {
    ret |= O_TRUNC;
  }
  if (fs::strip_open_flag(&flags, fs::OpenFlags::Create)) {
    ret |= O_CREAT;
  }
  if (fs::strip_open_flag(&flags, fs::OpenFlags::Exclusive)) {
    ret |= O_EXCL;
  }
  if (!fs::strip_open_flag(&flags, fs::OpenFlags::Inheritable)) {
    ret |= O_CLOEXEC;
#ifdef O_CLOFORK
    ret |= O_CLOFORK;
#endif
  }
  if (flags == fs::OpenFlags::Read) {
    ret |= O_RDONLY;
  } else if (flags == fs::OpenFlags::Write) {
    ret |= O_WRONLY;
  } else {
    ret |= O_RDWR;
  }
  return static_cast<int>(ret);
}

} // namespace yacsl::os::posix

#endif
