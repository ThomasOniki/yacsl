#include "yacsl/debug/panic.hpp"

#include <stdlib.h>

#include "yacsl/containers/string.hpp"
#include "yacsl/debug/log.hpp"

namespace yacsl::debug {

[[noreturn]] void panic_impl(containers::String const& formatted) noexcept {
  log(Logger::Level::Panic, formatted);
  flush_logger();
  abort();
}

} // namespace yacsl::debug
