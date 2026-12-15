#ifndef _WIN32

#include "yacsl/os/posix/oflag.hpp"
#include "yacsl/os/file.hpp"
#include <fcntl.h>

namespace yacsl::os::posix {

int to_oflag(File::OpenFlags flags) noexcept {
  unsigned int ret = 0;

  if (File::strip_open_flag(&flags, File::OpenFlags::Truncate)) {
    ret |= O_TRUNC;
  }
  if (File::strip_open_flag(&flags, File::OpenFlags::Create)) {
    ret |= O_CREAT;
  }
  if (File::strip_open_flag(&flags, File::OpenFlags::Exclusive)) {
    ret |= O_EXCL;
  }
  if (!File::strip_open_flag(&flags, File::OpenFlags::Inheritable)) {
    ret |= O_CLOEXEC;
#ifdef O_CLOFORK
    ret |= O_CLOFORK;
#endif
  }
  if (flags == File::OpenFlags::Read) {
    ret |= O_RDONLY;
  } else if (flags == File::OpenFlags::Write) {
    ret |= O_WRONLY;
  } else {
    ret |= O_RDWR;
  }
  return static_cast<int>(ret);
}

} // namespace yacsl::os::posix

#endif
