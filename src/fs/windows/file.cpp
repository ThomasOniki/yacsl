#ifdef _WIN32

#include "yacsl/fs/file.hpp"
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

void File::close(this File& self) noexcept {
  if (self._handle != NIL_HANDLE) {
    os::windows::try_win32(CloseHandle(self._handle));
  }
}

File File::open_stdin() noexcept { return GetStdHandle(STD_INPUT_HANDLE); }
File File::open_stdout() noexcept { return GetStdHandle(STD_OUTPUT_HANDLE); }
File File::open_stderr() noexcept { return GetStdHandle(STD_ERROR_HANDLE); }

// NOLINTBEGIN(readability-make-member-function-const)
usize File::write(this File& self, ranges::Slice<u8 const> data) noexcept {
  DWORD      ret        = 0;
  OVERLAPPED overlapped = {
      .Internal     = 0,
      .InternalHigh = 0,
      .Offset       = static_cast<DWORD>(self._cursor_pos),
      .OffsetHigh =
          static_cast<DWORD>(self._cursor_pos / meta::Limits<DWORD>::MAX),
      .hEvent = nullptr,
  };
  os::windows::try_win32(WriteFile(self._handle, data.data(),
                                   static_cast<DWORD>(data.len()), &ret,
                                   &overlapped));
  self._cursor_pos += data.len();
  self._size = math::max(self._size, self._cursor_pos);
  return static_cast<usize>(ret);
}

usize File::read(this File& self, ranges::Slice<u8> buffer) noexcept {
  DWORD      ret        = 0;
  OVERLAPPED overlapped = {
      .Internal     = 0,
      .InternalHigh = 0,
      .Offset       = static_cast<DWORD>(self._cursor_pos),
      .OffsetHigh =
          static_cast<DWORD>(self._cursor_pos / meta::Limits<DWORD>::MAX),
      .hEvent = nullptr,
  };
  os::windows::try_win32(ReadFile(self._handle, buffer.data(),
                                  static_cast<DWORD>(buffer.len()), &ret,
                                  &overlapped));
  self._cursor_pos += buffer.len();
  return static_cast<usize>(ret);
}

// NOLINTEND(readability-make-member-function-const)

bool File::is_tty(this File const& self) noexcept {
  if (self._is_tty == IsTtyFlag::NotComputed) {
    self._is_tty =
        static_cast<IsTtyFlag>(GetFileType(self._handle) == FILE_TYPE_CHAR);
  }
  return static_cast<bool>(self._is_tty);
}

[[nodiscard]] containers::Error<OpenError> File::access(char const* path,
                                                        AccessFlags flags) {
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
