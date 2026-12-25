#include "yacsl/debug/_extern_functions.hpp"
#include "yacsl/debug/log.hpp"
#include "yacsl/debug/panic.hpp"
#include "yacsl/debug/source_location.hpp"
#include "yacsl/debug/stack_trace.hpp"
#include "yacsl/fmt/format_string.hpp"
#include "yacsl/ranges/string_view.hpp"

namespace yacsl::debug::detail {

void extern_log_error(ranges::StringView msg, SourceLocation location) {
  log_error(msg, location);
}

void extern_panic(ranges::StringView msg, SourceLocation location) noexcept {
  panic(msg, location);
}

} // namespace yacsl::debug::detail
