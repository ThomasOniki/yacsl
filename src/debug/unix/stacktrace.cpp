#if !defined(_WIN32) && !defined(__EMSCRIPTEN__)

#include <unwind.h>

#include "yacsl/containers/vector.hpp"
#include "yacsl/debug/demangle.hpp"
#include "yacsl/debug/stack_trace.hpp"
#include "yacsl/ranges/string_view.hpp"
#include "yacsl/type_aliases.hpp"

#define _BSD_SOURCE // NOLINT(bugprone-reserved-identifier)
#include <dlfcn.h>

namespace yacsl::debug {

StackTrace StackTrace::current() noexcept {
  auto callback = [](struct _Unwind_Context* ctx,
                     void*                   pvoid) -> _Unwind_Reason_Code {
    StackTrace& self = *static_cast<StackTrace*>(pvoid);
    // NOLINTNEXTLINE(performance-no-int-to-ptr)
    self._addresses.push(reinterpret_cast<void*>(_Unwind_GetRegionStart(ctx)));
    return _URC_NO_REASON;
  };

  StackTrace ret;
  _Unwind_Backtrace(callback, &ret);
  return ret;
}

containers::Vector<StackTraceEntry, 16> const&
StackTrace::compute_entries(this StackTrace const& self) noexcept {
  if (self._entries.len() == self._addresses.len()) {
    return self._entries;
  }
  self._entries.resize(self._addresses.len());
  for (usize i = 0; i < self._addresses.len(); ++i) {
    Dl_info info;
    if (dladdr(self._addresses[i], &info) != 0) {
      self._entries[i] = {
          .caller =
              info.dli_sname != nullptr ? debug::demangle(info.dli_sname) : "",
          .object       = ranges::StringView(info.dli_fname),
          .base_address = info.dli_fbase,
          .address      = self._addresses[i],
      };
    }
  }
  return self._entries;
}

} // namespace yacsl::debug

#endif
