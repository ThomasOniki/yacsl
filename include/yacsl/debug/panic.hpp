#pragma once

#include "yacsl/compiler/export.hpp"
#include "yacsl/containers/string.hpp"
#include "yacsl/debug/source_location.hpp"
#include "yacsl/debug/stack_trace.hpp"
#include "yacsl/fmt/format_string.hpp"
#include "yacsl/memory/lifetimes.hpp"

namespace yacsl::debug {

[[noreturn]] void
panic(containers::String const& formatted = "(no message provided)",
      SourceLocation location = SourceLocation::current()) noexcept YACSL_API;

template <typename... Args>
[[noreturn]]
void panic(fmt::FormatString<Args...> const& fmt, Args&&... args) noexcept {
  panic(fmt::format(fmt, memory::forward<Args>(args)...));
}

#ifdef NDEBUG
template <typename... Args>
[[noreturn]]
void unreachable(fmt::FormatString<Args...> const& /*fmt*/,
                 Args&&... /*args*/) noexcept {
  __builtin_unreachable();
}

#else
template <typename... Args>
[[noreturn]]
void unreachable(fmt::FormatString<Args...> const& fmt,
                 Args&&... args) noexcept {
  panic(containers::String("[UNREACHABLE] ") +
        fmt::format(fmt, memory::forward<Args>(args)...));
}

#endif

} // namespace yacsl::debug
