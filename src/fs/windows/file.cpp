#ifdef _WIN32

#include "yacsl/debug/assert.hpp"
#include "yacsl/debug/panic.hpp"
#include "yacsl/math/arithmetic.hpp"
#include "yacsl/meta/limits.hpp"
#include "yacsl/os/windows/win_err.hpp"
#include "yacsl/type_aliases.hpp"
#include <accctrl.h>
#include <aclapi.h>
#include <errhandlingapi.h>
#include <fileapi.h>
#include <intsafe.h>
#include <minwinbase.h>
#include <minwindef.h>
#include <windows.h>
#include <winnt.h>

namespace yacsl::fs {

containers::Result<HANDLE, File::OpenError>
File::open_handle(char const* path, File::OpenFlags flags) noexcept {
  DWORD access = 0;
  if (strip_open_flag(&flags, File::OpenFlags::Read)) {
    access |= GENERIC_READ;
  }
  if (strip_open_flag(&flags, File::OpenFlags::Write)) {
    access |= GENERIC_WRITE;
  }
  SECURITY_ATTRIBUTES security_attr = {
      .nLength              = sizeof(SECURITY_ATTRIBUTES),
      .lpSecurityDescriptor = nullptr,
      .bInheritHandle =
          strip_open_flag(&flags, File::OpenFlags::Inheritable) ? TRUE : FALSE,
  };

  bool const trunc  = strip_open_flag(&flags, File::OpenFlags::Truncate);
  bool       create = strip_open_flag(&flags, File::OpenFlags::Create);
  bool const excl   = strip_open_flag(&flags, File::OpenFlags::Exclusive);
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
      path, access, FILE_SHARE_DELETE | FILE_SHARE_READ | FILE_SHARE_WRITE,
      &security_attr, creation_disposition, FILE_ATTRIBUTE_NORMAL, nullptr);

  if (handle == INVALID_HANDLE_VALUE) {
    DWORD err = GetLastError();
    switch (err) {
    case ERROR_FILE_NOT_FOUND:
      return File::OpenError::NotFound;
    case ERROR_ALREADY_EXISTS:
      return File::OpenError::AlreadyExists;
    case ERROR_ACCESS_DENIED:
      return File::OpenError::PermissionDenied;
    default:
      debug::panic("CreateFileA failed: {}", win_err_str(err));
    }
  }

  return handle;
}

void File::close(this File& self) noexcept {
  if (self.handle_ != NIL_HANDLE) {
    os::windows::try_win32(CloseHandle(self.handle_));
  }
}

File File::open_stdin() noexcept {
  File opened;
  opened.handle_ = GetStdHandle(STD_INPUT_HANDLE);
  return opened;
}
File File::open_stdout() noexcept {
  File opened;
  opened.handle_ = GetStdHandle(STD_OUTPUT_HANDLE);
  return opened;
}
File File::open_stderr() noexcept {
  File opened;
  opened.handle_ = GetStdHandle(STD_ERROR_HANDLE);
  return opened;
}

// NOLINTBEGIN(readability-make-member-function-const)
usize File::write(this File& self, ranges::Slice<u8 const> data) noexcept {
  DWORD      ret        = 0;
  OVERLAPPED overlapped = {
      .Internal     = 0,
      .InternalHigh = 0,
      .Offset       = static_cast<DWORD>(self.cursor_pos_),
      .OffsetHigh =
          static_cast<DWORD>(self.cursor_pos_ / meta::Limits<DWORD>::MAX),
      .hEvent = nullptr,
  };
  os::windows::try_win32(WriteFile(self.handle_, data.data(),
                                   static_cast<DWORD>(data.len()), &ret,
                                   &overlapped));
  self.cursor_pos_ += data.len();
  self.size_ = math::max(self.size_, self.cursor_pos_);
  return static_cast<usize>(ret);
}

usize File::read(this File& self, ranges::Slice<u8> buffer) noexcept {
  DWORD      ret        = 0;
  OVERLAPPED overlapped = {
      .Internal     = 0,
      .InternalHigh = 0,
      .Offset       = static_cast<DWORD>(self.cursor_pos_),
      .OffsetHigh =
          static_cast<DWORD>(self.cursor_pos_ / meta::Limits<DWORD>::MAX),
      .hEvent = nullptr,
  };
  os::windows::try_win32(ReadFile(self.handle_, buffer.data(),
                                  static_cast<DWORD>(buffer.len()), &ret,
                                  &overlapped));
  self.cursor_pos_ += buffer.len();
  return static_cast<usize>(ret);
}

// NOLINTEND(readability-make-member-function-const)

bool File::is_tty(this File const& self) noexcept {
  if (self.is_tty_ == IsTtyFlag::NotComputed) {
    self.is_tty_ =
        static_cast<IsTtyFlag>(GetFileType(self.handle_) == FILE_TYPE_CHAR);
  }
  return static_cast<bool>(self.is_tty_);
}

[[nodiscard]] containers::Error<File::OpenError>
File::access(char const* path, AccessFlags flags) {
  SECURITY_DESCRIPTOR desc       = {};
  DWORD               needed_len = 0;
  if (GetFileSecurityA(path, DACL_SECURITY_INFORMATION, &desc, sizeof(desc),
                       &needed_len) == FALSE) {
    DWORD err = GetLastError();
    switch (err) {
    case ERROR_FILE_NOT_FOUND:
      return OpenError::NotFound;
    case ERROR_NOACCESS:
      return OpenError::PermissionDenied;
    default:
      debug::panic("GetFileSecurityA() failed: {}",
                   os::windows::win_err_str(err));
    }
  }
  debug::assert_eq(sizeof(desc), needed_len);
  TRUSTEE_A trustee = {
      .pMultipleTrustee         = nullptr,
      .MultipleTrusteeOperation = NO_MULTIPLE_TRUSTEE,
      .TrusteeForm              = TRUSTEE_IS_NAME,
      .TrusteeType              = TRUSTEE_IS_USER,
      // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast)
      .ptstrName = const_cast<char*>("CURRENT_USER"),
  };
  ACCESS_MASK access = 0;
  os::windows::check_win_err(
      GetEffectiveRightsFromAclA(desc.Dacl, &trustee, &access));

  if (static_cast<u8>(flags & AccessFlags::Read) > 0 &&
      (access & GENERIC_READ) == 0) {
    return OpenError::PermissionDenied;
  }
  if (static_cast<u8>(flags & AccessFlags::Write) > 0 &&
      (access & GENERIC_WRITE) == 0) {
    return OpenError::PermissionDenied;
  }
  if (static_cast<u8>(flags & AccessFlags::Execute) > 0 &&
      (access & GENERIC_EXECUTE) == 0) {
    return OpenError::PermissionDenied;
  }
  return utils::NIL;
}

} // namespace yacsl::fs

#endif
