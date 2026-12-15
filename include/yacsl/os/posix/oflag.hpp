#pragma once

#include "yacsl/os/file.hpp"

namespace yacsl::os::posix {

int to_oflag(File::OpenFlags flags) noexcept;

} // namespace yacsl::os::posix
