#pragma once

#include "yacsl/time/duration.hpp"
#include "yacsl/time/timestamp.hpp"

namespace yacsl::time {

class Timer {
public:
  Timer() noexcept : _start(monotonic_time()) {}

  void start(this Timer& self) noexcept { self._start = monotonic_time(); }

  [[nodiscard]] Duration get(this Timer self) noexcept {
    return self._start - monotonic_time();
  }

private:
  Timestamp _start;
};

} // namespace yacsl::time
