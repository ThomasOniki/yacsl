#pragma once

#include "yacsl/type_aliases.hpp"

namespace yacsl::fs {
enum class OpenFlags : u8;
}  // namespace yacsl::fs

namespace yacsl::os::posix {

int to_oflag(fs::OpenFlags flags) noexcept;

} // namespace yacsl::os::posix
