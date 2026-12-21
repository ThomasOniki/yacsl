#ifdef _WIN32

#include "yacsl/fs/common.hpp"
#include "yacsl/containers/result.hpp"
#include "yacsl/os/windows/win_err.hpp"
#include <fileapi.h>
#include <handleapi.h>

namespace yacsl::fs {

containers::Result<HANDLE, OpenError> open_handle(Path const& path,
                                                  OpenFlags   flags) noexcept {
  DWORD access = 0;
  if (strip_open_flag(&flags, OpenFlags::Read)) {
    access |= GENERIC_READ;
  }
  if (strip_open_flag(&flags, OpenFlags::Write)) {
    access |= GENERIC_WRITE;
  }
  SECURITY_ATTRIBUTES security_attr = {
      .nLength              = sizeof(SECURITY_ATTRIBUTES),
      .lpSecurityDescriptor = nullptr,
      .bInheritHandle =
          strip_open_flag(&flags, OpenFlags::Inheritable) ? TRUE : FALSE,
  };

  bool const trunc  = strip_open_flag(&flags, OpenFlags::Truncate);
  bool       create = strip_open_flag(&flags, OpenFlags::Create);
  bool const excl   = strip_open_flag(&flags, OpenFlags::Exclusive);
  DWORD      creation_disposition = 0;

  if (create) {
    if (excl) {
      creation_disposition = CREATE_NEW;
    } else if (trunc) {
      creation_disposition = CREATE_ALWAYS;
    } else {
      creation_disposition = OPEN_ALWAYS;
    }
  } else {
    if (trunc) {
      creation_disposition = TRUNCATE_EXISTING;
    } else {
      creation_disposition = OPEN_EXISTING;
    }
  }

  HANDLE handle = CreateFileA(
      path.c_str(), access,
      FILE_SHARE_DELETE | FILE_SHARE_READ | FILE_SHARE_WRITE, &security_attr,
      creation_disposition, FILE_ATTRIBUTE_NORMAL, nullptr);

  if (handle == INVALID_HANDLE_VALUE) {
    DWORD err = GetLastError();
    switch (err) {
    case ERROR_FILE_NOT_FOUND:
      return OpenError::NotFound;
    case ERROR_ALREADY_EXISTS:
      return OpenError::AlreadyExists;
    case ERROR_ACCESS_DENIED:
      return OpenError::PermissionDenied;
    default:
      debug::panic("CreateFileA failed: {}", os::windows::win_err_str(err));
    }
  }

  return handle;
}

} // namespace yacsl::fs

#endif
