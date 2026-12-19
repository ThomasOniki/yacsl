#ifdef _WIN32

#include "yacsl/containers/string.hpp"
#include "yacsl/containers/vector.hpp"
#include "yacsl/debug/assert.hpp"
#include "yacsl/debug/stack_trace.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/os/windows/win_err.hpp"
#include "yacsl/type_aliases.hpp"
#include <libloaderapi.h>
#include <processthreadsapi.h>
#include <psapi.h>
#include <windows.h>
#include <winnt.h>

namespace yacsl::debug {

StackTrace StackTrace::current() noexcept {
  StackTrace ret;
  ret._addresses.resize(ret._addresses.capacity());
  DWORD size =
      RtlCaptureStackBackTrace(0, static_cast<DWORD>(ret._addresses.len()),
                               ret._addresses.data(), nullptr);
  while (size == ret._addresses.len()) {
    ret._addresses.resize(ret._addresses.capacity() * 2);
    size = RtlCaptureStackBackTrace(
        size, static_cast<DWORD>(ret._addresses.len()) - size,
        ret._addresses.data(), nullptr);
  }
  ret._addresses.resize(size);
  return ret;
}

containers::Vector<StackTraceEntry, 16> const&
StackTrace::compute_entries(this StackTrace const& self) noexcept {
  if (self._entries.len() == self._addresses.len()) {
    return self._entries;
  }
  self._entries.resize(self._addresses.len());
  for (usize i = 0; i < self._addresses.len(); ++i) {
    HMODULE module = nullptr;
    os::windows::try_win32(
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                           static_cast<LPCSTR>(self._addresses[i]), &module));

    containers::String module_name;
    module_name.resize(128);
    DWORD len = GetModuleFileNameA(module, module_name.data(),
                                   static_cast<DWORD>(module_name.len()));
    while (len == module_name.len()) {
      module_name.resize(module_name.len() * 2);
      len = GetModuleFileNameA(module, module_name.data(),
                               static_cast<DWORD>(module_name.len()));
    }
    module_name.resize(len);
    assert_(len > 0, "GetModuleFileNameA failed(): {}",
            os::windows::win_err_str());

    MODULEINFO info = {};
    GetModuleInformation(GetCurrentProcess(), module, &info,
                         sizeof(MODULEINFO));

    FreeLibrary(module);

    self._entries[i] = {
        .caller       = containers::String(),
        .object       = memory::move(module_name),
        .base_address = info.lpBaseOfDll,
        .address      = self._addresses[i],
    };
  }
  return self._entries;
}

} // namespace yacsl::debug

#endif
