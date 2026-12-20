#pragma once

#include "yacsl/fs/common.hpp"

namespace yacsl::os::posix {

int to_oflag(fs::OpenFlags flags) noexcept;

} // namespace yacsl::os::posix
