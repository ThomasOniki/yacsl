#pragma once

#include "yacsl/compiler/export.hpp"
#include "yacsl/containers/option.hpp"
#include "yacsl/containers/stack_array.hpp"
#include "yacsl/containers/string.hpp"
#include "yacsl/fmt/format_string.hpp"
#include "yacsl/fs/file.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/ranges/string_view.hpp"
#include "yacsl/threads/atomic.hpp"
#include "yacsl/threads/mpsc_ring_buffer.hpp"
#include "yacsl/threads/thread.hpp"
#include "yacsl/type_aliases.hpp"
#include <sched.h>
#include <stdlib.h>

namespace yacsl::debug {

class Logger {
public:
  enum class Level : u8 {
    Trace3  = 0,
    Trace2  = 1,
    Trace1  = 2,
    Debug   = 3,
    Info    = 4,
    Notice  = 5,
    Warning = 6,
    Error   = 7,
    Panic   = 8,
    None    = 9,
  };

  static constexpr Level DEFAULT_LOG_LEVEL = Level::Info;

  struct CreateInfo {
    fs::File output;
    fs::File error;
    Level    level;
    Level    stacktrace_level;
  };

  Logger(CreateInfo info) noexcept
      : _output(memory::move(info.output)), _error(memory::move(info.error)),
        _level(info.level), _stacktrace_level(info.stacktrace_level) {}

  Logger(fs::File&& output, fs::File&& error) noexcept
      : _output(memory::move(output)), _error(memory::move(error)) {
    containers::StackArray<ranges::StringView, 10> level_names = {
        "trace3", "trace2",  "trace1", "debug", "info",
        "notice", "warning", "error",  "panic", "none",
    };

    char const* env_lvl = getenv("YACSL_LOG_LEVEL");

    if (env_lvl != nullptr) {
      auto name = ranges::StringView(env_lvl);
      for (auto const idx : level_names.indices()) {
        if (name == level_names[idx]) {
          _level = static_cast<Level>(idx);
          break;
        }
      }
    }

    char const* env_stacktrace_lvl = getenv("YACSL_STACKTRACE_LEVEL");
    if (env_stacktrace_lvl != nullptr) {
      auto name = ranges::StringView(env_stacktrace_lvl);
      for (auto const idx : level_names.indices()) {
        if (name == level_names[idx]) {
          _stacktrace_level = static_cast<Level>(idx);
          break;
        }
      }
    }
  }

  Logger() : Logger(fs::File::open_stdout(), fs::File::open_stderr()) {}

  ~Logger() noexcept { _work.store(Work::Stop, threads::MemoryOrder::Release); }

  Logger(Logger const&)            = delete;
  Logger(Logger&&)                 = delete;
  Logger& operator=(Logger const&) = delete;
  Logger& operator=(Logger&&)      = delete;

  [[nodiscard]] static Logger& get_default_instance() noexcept YACSL_API;

  [[nodiscard]] Level level(this Logger const& self) noexcept {
    return self._level;
  }

  void flush(this Logger& self) noexcept {
    self._work.store(Work::Flush, threads::MemoryOrder::Release);
    self._ring.push({
        .formatted  = "",
        .stacktrace = StackTrace(),
        .location   = SourceLocation(),
        .level      = Level::None,
    });
    while (self._work.load(threads::MemoryOrder::Acquire) == Work::Flush) {
      sched_yield();
    }
  }

  template <typename... Args>
  void trace3(this Logger& self, fmt::FormatString<Args...> const& fmt,
              Args&&... args) {
    self.log(Level::Trace3, fmt, memory::forward<Args>(args)...);
  }
  template <typename... Args>
  void trace2(this Logger& self, fmt::FormatString<Args...> const& fmt,
              Args&&... args) {
    self.log(Level::Trace2, fmt, memory::forward<Args>(args)...);
  }
  template <typename... Args>
  void trace1(this Logger& self, fmt::FormatString<Args...> const& fmt,
              Args&&... args) {
    self.log(Level::Trace1, fmt, memory::forward<Args>(args)...);
  }
  template <typename... Args>
  void debug(this Logger& self, fmt::FormatString<Args...> const& fmt,
             Args&&... args) {
    self.log(Level::Debug, fmt, memory::forward<Args>(args)...);
  }
  template <typename... Args>
  void info(this Logger& self, fmt::FormatString<Args...> const& fmt,
            Args&&... args) {
    self.log(Level::Info, fmt, memory::forward<Args>(args)...);
  }
  template <typename... Args>
  void notice(this Logger& self, fmt::FormatString<Args...> const& fmt,
              Args&&... args) {
    self.log(Level::Notice, fmt, memory::forward<Args>(args)...);
  }
  template <typename... Args>
  void warn(this Logger& self, fmt::FormatString<Args...> const& fmt,
            Args&&... args) {
    self.log(Level::Warning, fmt, memory::forward<Args>(args)...);
  }
  template <typename... Args>
  void error(this Logger& self, fmt::FormatString<Args...> const& fmt,
             Args&&... args) {
    self.log(Level::Error, fmt, memory::forward<Args>(args)...);
  }
  template <typename... Args>
  void panic(this Logger& self, fmt::FormatString<Args...> const& fmt,
             Args&&... args) {
    self.log(Level::Panic, fmt, memory::forward<Args>(args)...);
  }

  void log(this Logger& self, Level lvl, containers::String const& formatted,
           SourceLocation location = SourceLocation::current()) noexcept {
    if (lvl < self._level) {
      return;
    }
    self._ring.emplace(formatted, StackTrace::current(), location, lvl);
  }

  template <typename... Args>
  void log(this Logger& self, Level lvl, fmt::FormatString<Args...> const& fmt,
           Args&&... args) {
    if (lvl < self._level) {
      return;
    }
    self.log(lvl, fmt::format(fmt, memory::forward<Args>(args)...),
             fmt.source_location());
  }

private:
  struct Message {
    containers::String formatted;
    StackTrace         stacktrace;
    SourceLocation     location;
    Level              level;
  };

  void write_message(this Logger& self, Message const& msg) {
    constexpr containers::StackArray<ranges::StringView, 10> prefixes = {
        "[TRACE 3] ", "[TRACE 2] ", "[TRACE 1] ", "[DEBUG] ", "[INFO] ",
        "[NOTICE] ",  "[WARNING] ", "[ERROR] ",   "[PANIC] ", "",
    };
    constexpr containers::StackArray<ranges::StringView, 10> colored_prefixes =
        {
            "[TRACE 3] ",          "[TRACE 2] ",
            "[TRACE 1] ",          "[[36mDEBUG[0m] ",
            "[[32mINFO[0m] ",    "[[34mNOTICE[0m] ",
            "[[33mWARNING[0m] ", "[[31mERROR[0m] ",
            "[[41mPANIC[0m] ",   "",
    };

    if (msg.level == Level::None) {
      self._error.write(msg.formatted.bytes());
      return;
    }

    fs::File* file = msg.level >= Level::Error ? &self._error : &self._output;

    ranges::StringView prefix =
        file->is_tty() ? colored_prefixes[static_cast<u8>(msg.level)]
                       : prefixes[static_cast<u8>(msg.level)];
    containers::String full =
        msg.level >= self._stacktrace_level
            ? fmt::format("{}{}\n{}\n{}\n", prefix, msg.formatted, msg.location,
                          msg.stacktrace)
            : fmt::format("{}{}\n", prefix, msg.formatted);
    file->write(full.bytes());
  }

  static void* work(void* pvoid) noexcept {
    Logger& self = *static_cast<Logger*>(pvoid);
    for (;;) {
      Work work = self._work.load(threads::MemoryOrder::Acquire);
      if (work == Work::Spin) {
        self.write_message(self._ring.pop());
      } else {
        for (containers::Option<Message> option = self._ring.try_pop();
             option.is_value(); option          = self._ring.try_pop()) {
          self.write_message(option.value_unchecked());
        }

        if (work == Work::Stop) {
          break;
        }

        self._work.store(Work::Spin, threads::MemoryOrder::Release);
      }
    }
    return nullptr;
  }

private:
  threads::MPSCRingBuffer<Message, 64> _ring;
  fs::File                             _output;
  fs::File                             _error;

  enum class Work : u8 {
    Spin  = 0,
    Flush = 1,
    Stop  = 2,
  };
  threads::Thread       _worker           = {work, static_cast<void*>(this)};
  threads::Atomic<Work> _work             = Work::Spin;
  Level                 _level            = DEFAULT_LOG_LEVEL;
  Level                 _stacktrace_level = Level::Error;
};

inline void flush_logger() noexcept { Logger::get_default_instance().flush(); }

// lvl is used to determine if it needs to output to the output file or error
// file.
inline void log(Logger::Level lvl, containers::String const& formatted,
                SourceLocation location = SourceLocation::current()) noexcept {
  Logger::get_default_instance().log(lvl, formatted, location);
}
template <typename... Args>
void log(Logger::Level lvl, fmt::FormatString<Args...> const& fmt,
         Args&&... args) noexcept {
  Logger::get_default_instance().log(lvl, fmt, memory::forward<Args>(args)...);
}

inline void
log_trace3(containers::String const& formatted,
           SourceLocation location = SourceLocation::current()) noexcept {
  log(Logger::Level::Trace3, formatted, location);
}
inline void
log_trace2(containers::String const& formatted,
           SourceLocation location = SourceLocation::current()) noexcept {
  log(Logger::Level::Trace2, formatted, location);
}
inline void
log_trace1(containers::String const& formatted,
           SourceLocation location = SourceLocation::current()) noexcept {
  log(Logger::Level::Trace1, formatted, location);
}
inline void
log_debug(containers::String const& formatted,
          SourceLocation location = SourceLocation::current()) noexcept {
  log(Logger::Level::Debug, formatted, location);
}
inline void
log_info(containers::String const& formatted,
         SourceLocation location = SourceLocation::current()) noexcept {
  log(Logger::Level::Info, formatted, location);
}
inline void
log_notice(containers::String const& formatted,
           SourceLocation location = SourceLocation::current()) noexcept {
  log(Logger::Level::Notice, formatted, location);
}
inline void
log_warning(containers::String const& formatted,
            SourceLocation location = SourceLocation::current()) noexcept {
  log(Logger::Level::Warning, formatted, location);
}
inline void
log_error(containers::String const& formatted,
          SourceLocation location = SourceLocation::current()) noexcept {
  log(Logger::Level::Error, formatted, location);
}

template <typename... Args>
void log_trace3(fmt::FormatString<Args...> const& fmt,
                Args&&... args) noexcept {
  log(Logger::Level::Trace3, fmt, memory::forward<Args>(args)...);
}
template <typename... Args>
void log_trace2(fmt::FormatString<Args...> const& fmt,
                Args&&... args) noexcept {
  log(Logger::Level::Trace2, fmt, memory::forward<Args>(args)...);
}
template <typename... Args>
void log_trace1(fmt::FormatString<Args...> const& fmt,
                Args&&... args) noexcept {
  log(Logger::Level::Trace1, fmt, memory::forward<Args>(args)...);
}
template <typename... Args>
void log_debug(fmt::FormatString<Args...> const& fmt, Args&&... args) noexcept {
  log(Logger::Level::Debug, fmt, memory::forward<Args>(args)...);
}
template <typename... Args>
void log_info(fmt::FormatString<Args...> const& fmt, Args&&... args) noexcept {
  log(Logger::Level::Info, fmt, memory::forward<Args>(args)...);
}
template <typename... Args>
void log_notice(fmt::FormatString<Args...> const& fmt,
                Args&&... args) noexcept {
  log(Logger::Level::Notice, fmt, memory::forward<Args>(args)...);
}
template <typename... Args>
void log_warning(fmt::FormatString<Args...> const& fmt,
                 Args&&... args) noexcept {
  log(Logger::Level::Warning, fmt, memory::forward<Args>(args)...);
}
template <typename... Args>
void log_error(fmt::FormatString<Args...> const& fmt, Args&&... args) noexcept {
  log(Logger::Level::Error, fmt, memory::forward<Args>(args)...);
}

} // namespace yacsl::debug
