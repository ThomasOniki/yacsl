#ifndef _WIN32

#include "yacsl/os/posix/oflag.hpp"
#include "yacsl/fs/file.hpp"
#include <fcntl.h>

namespace yacsl::os::posix {

int to_oflag(fs::File::OpenFlags flags) noexcept {
  unsigned int ret = 0;

  if (fs::File::strip_open_flag(&flags, fs::File::OpenFlags::Truncate)) {
    ret |= O_TRUNC;
  }
  if (fs::File::strip_open_flag(&flags, fs::File::OpenFlags::Create)) {
    ret |= O_CREAT;
  }
  if (fs::File::strip_open_flag(&flags, fs::File::OpenFlags::Exclusive)) {
    ret |= O_EXCL;
  }
  if (!fs::File::strip_open_flag(&flags, fs::File::OpenFlags::Inheritable)) {
    ret |= O_CLOEXEC;
#ifdef O_CLOFORK
    ret |= O_CLOFORK;
#endif
  }
  if (flags == fs::File::OpenFlags::Read) {
    ret |= O_RDONLY;
  } else if (flags == fs::File::OpenFlags::Write) {
    ret |= O_WRONLY;
  } else {
    ret |= O_RDWR;
  }
  return static_cast<int>(ret);
}

} // namespace yacsl::os::posix

#endif
