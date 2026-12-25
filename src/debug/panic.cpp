#include "yacsl/debug/panic.hpp"

#include <stdlib.h>

#include "yacsl/containers/string.hpp"
#include "yacsl/debug/log.hpp"

namespace yacsl::debug {

[[noreturn]] void panic(containers::String const& formatted,
                        SourceLocation            location) noexcept {
  log(Logger::Level::Panic, formatted, location);
  flush_logger();
  abort();
}

} // namespace yacsl::debug
