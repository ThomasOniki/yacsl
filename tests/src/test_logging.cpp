#include <assert.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "test_utils.hpp"
#include "yacsl/containers/result.hpp"
#include "yacsl/containers/stack_array.hpp"
#include "yacsl/containers/union.hpp"
#include "yacsl/debug/log.hpp"
#include "yacsl/fmt/format_string.hpp"
#include "yacsl/fs/common.hpp"
#include "yacsl/fs/file.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/ranges/initializer_list.hpp"
#include "yacsl/ranges/string_view.hpp"
#include "yacsl/testing/run.hpp"
#include "yacsl/type_aliases.hpp"

static void check(char const* expected) {
  static constexpr size_t buf_size     = 4096;
  size_t const            expected_len = strlen(expected);

  assert(expected_len - 2 < buf_size);
  yacsl::containers::StackArray<char, buf_size, size_t> buf = {};
  memcpy(buf.data(), expected, expected_len);
  buf[expected_len] = '\n';

  yacsl::containers::StackArray<char, buf_size> logs = {};
  // NOLINTNEXTLINE(android-cloexec-fopen)
  FILE* file = fopen("test_logs.txt", "rb");
  if (file == nullptr) {
    fputs(R"(Failed to fopen("test_logs.txt", "rb"))", stderr);
    abort();
  }
  (void)fread(logs.data(), sizeof(logs), 1, file);
  // NOLINTNEXTLINE(android-cloexec-fopen)
  (void)fclose(file);

  // NOLINTNEXTLINE(android-cloexec-fopen)
  FILE* truncated = fopen("test_logs.txt", "w");
  if (truncated == nullptr) {
    fputs(R"(Failed to fopen("test_logs.txt", "w"))", stderr);
    abort();
  }
  // NOLINTNEXTLINE(android-cloexec-fopen)
  (void)fclose(truncated);

  EXPECT(memcmp(static_cast<void*>(logs.data()),
                static_cast<void const*>(buf.data()), buf_size) == 0,
         "Expected\n%s,got\n%s.\n", buf.data(), logs.data());
}

namespace test_ns {
// NOLINTNEXTLINE(cppcoreguidelines-use-enum-class, misc-use-internal-linkage)
enum Enum1 : yacsl::u16 {
  Zero        = 0,
  FiveHundred = 500,
};
// NOLINTNEXTLINE(misc-use-internal-linkage)
enum class EnumClass : yacsl::u16 {
  Zero        = 0,
  FiveHundred = 500,
};
} // namespace test_ns

template <typename... Args>
static void log_to_file(yacsl::debug::Logger::Level              lvl,
                        yacsl::fmt::FormatString<Args...> const& fmt,
                        Args&&... args) {
  yacsl::fs::OpenFlags flags = yacsl::fs::OpenFlags::Write |
                               yacsl::fs::OpenFlags::Create |
                               yacsl::fs::OpenFlags::Truncate;
  yacsl::debug::Logger logger({
      .output           = yacsl::fs::File::open("test_logs.txt", flags).value(),
      .error            = yacsl::fs::File::open("test_logs.txt", flags).value(),
      .level            = yacsl::debug::Logger::Level::Trace3,
      .stacktrace_level = yacsl::debug::Logger::Level::None,
  });
  logger.log(lvl, fmt, yacsl::memory::forward<Args>(args)...);
}

using enum yacsl::debug::Logger::Level;

static void test_logging() {
  log_to_file(Trace3, "Hello, {}", "world!");
  check("[TRACE 3] Hello, world!");

  log_to_file(Trace2, "decimal: {}, hex: {x}, binary: {b}, octal: {o}.", 5,
              0x3a, 0b101, 075);
  check("[TRACE 2] decimal: 5, hex: 3a, binary: 101, octal: 75.");

  log_to_file(
      Trace1,
      "Alternate forms: {#x}, {#b}, {#o}. Uppercase: {X}, {B}, {#X}, {#B}",
      0x3a, 0b101, 075, 0X3A, 0B101, 0X3A, 0B101);
  check("[TRACE 1] Alternate forms: 0x3a, 0b101, 075. Uppercase: 3A, 101, "
        "0X3A, 0B101");

  log_to_file(Debug, "aligned: {010}, centered: {*^7}, left, binary: {<#8b}.",
              96, 737, 0b1101);
  check("[DEBUG] aligned: 0000000096, centered: **737**, left, binary: "
        "0b1101  "
        ".");

  log_to_file(
      Info, "explicit + sign: {0+10}. space for plus sign: {*^ #9x}, {*^ #9x}",
      386, 0xaf, -0xaf);
  check("[INFO] explicit + sign: 000000+386. space for plus sign: ** 0xaf**, "
        "**-0xaf**");

  log_to_file(Warning, "int list: {}, hex int list: {08x}",
              yacsl::ranges::InitializerList<int>{0, -1, 20, -35},
              yacsl::ranges::InitializerList<int>{0xF, -0x1a, 0x1, 0x0});
  check("[WARNING] int list: [0, -1, 20, -35], hex int list: [0000000f, "
        "00000-1a, 00000001, "
        "00000000]");

  log_to_file(Error, "centered wstring: |{^10}|", L"hello");
  check("[ERROR] centered wstring: |  hello   |");

  log_to_file(Panic, "debug char: {?}, debug string: {?}", '\n',
              "\x17\0abcde\n\t");
  check(R"([PANIC] debug char: '\n', debug string: "\x17\0abcde\n\t")");

  log_to_file(Info, "floats: {}, {}", 10.05, -42.42F);
  check("[INFO] floats: 10.05, -42.42");

  log_to_file(Info, "minus .5: {}", -0.5F);
  check("[INFO] minus .5: -0.50");

  log_to_file(Info, "with padding: {10.5}, {*>10.5}", 10.05, -42.42F);
  check("[INFO] with padding:   10.05000, *-42.42000");

  {
    int var = 0;
    log_to_file(Info, "pointer: {}", &var);
    yacsl::containers::StackArray<char, 256> buf = {};
    // the %p format is implementation defined
    [[maybe_unused]] int printed =
        snprintf(buf.data(), 256, "[INFO] pointer: %#" PRIxPTR,
                 reinterpret_cast<uintptr_t>(&var));
    assert(printed > 0);
    check(buf.data());
  }

  log_to_file(Info, "unicode char: {}, debug wstring with unicode: {*>3?}",
              U'😁', L"nerd emoji: 🤓");
  check("[INFO] unicode char: 😁, debug wstring with unicode: \"nerd emoji: "
        "🤓\"");

  log_to_file(
      Info, "char16_t string range: {*^10}",
      yacsl::ranges::InitializerList<
          yacsl::ranges::GenericStringView<char16_t>>{
          u"foo",
          u"bar",
          u"🤓",
          u"⭐",
          u"The emoji aren't padded correctly because they use 4 UTF-8 chars.",
      });
  check("[INFO] char16_t string range: [***foo****, ***bar****, ***🤓***, "
        "***⭐****, "
        "The emoji aren't padded correctly because they use 4 UTF-8 chars.]");

  log_to_file(Info, "debug char16_t string: {?}",
              u"nerd emoji (again): 🤓, newline: \n");
  check("[INFO] debug char16_t string: \"nerd emoji (again): 🤓, newline: "
        "\\n\"");

  log_to_file(Info, "enum format: {}", test_ns::Enum1::Zero);
  check("[INFO] enum format: test_ns::Zero");
  log_to_file(Info, "values >= 256 are formatted as casted ints: {}",
              test_ns::Enum1::FiveHundred);
  check("[INFO] values >= 256 are formatted as casted ints: "
        "(test_ns::Enum1)500");
  log_to_file(Info, "Same for unamed values: {}", test_ns::Enum1{1});
  check("[INFO] Same for unamed values: (test_ns::Enum1)1");

  log_to_file(Info, "With enum classes: {}, {}, {}", test_ns::EnumClass::Zero,
              test_ns::EnumClass::FiveHundred, test_ns::EnumClass{1});
  check("[INFO] With enum classes: test_ns::EnumClass::Zero, "
        "(test_ns::EnumClass)500, "
        "(test_ns::EnumClass)1");

  log_to_file(Info, "With padding: {*<30} {*^30} {*>30}", test_ns::Enum1::Zero,
              test_ns::Enum1::Zero, test_ns::Enum1::Zero);
  check("[INFO] With padding: test_ns::Zero***************** "
        "********test_ns::Zero********* "
        "*****************test_ns::Zero");

  log_to_file(Info, "With padding: {*<30} {*^30} {*>30}",
              test_ns::EnumClass::FiveHundred, test_ns::EnumClass::FiveHundred,
              test_ns::EnumClass::FiveHundred);
  check("[INFO] With padding: (test_ns::EnumClass)500******* "
        "***(test_ns::EnumClass)500**** "
        "*******(test_ns::EnumClass)500");

  using yacsl::containers::Result;
  log_to_file(Info, "Result: {}, {}", Result<int, char>(10),
              Result<int, char>('a'));
  check("[INFO] Result: 10, a");

  log_to_file(Info, "Debug result: {?}, {?}", Result<int, char>(10),
              Result<int, char>('a'));
  check("[INFO] Debug result: (value) 10, (error) a");

  log_to_file(Info, "Padded result: {*^10}, {>6}", Result<int, char>(10),
              Result<int, char>('a'));
  check("[INFO] Padded result: ****10****,      a");

  log_to_file(Info, "Padded debug result: {*^15?}, {>6?}",
              Result<int, char>(10), Result<int, char>('a'));
  check("[INFO] Padded debug result: **(value) 10***, (error) a");

  using yacsl::containers::Union;
  log_to_file(Info, "Union: {}, {}", Union<int, char>(10),
              Union<int, char>('a'));
  check("[INFO] Union: 10, a");

  log_to_file(Info, "Debug union: {?}, {?}", Union<int, char>(10),
              Union<int, char>('a'));
  check("[INFO] Debug union: (variant 0) 10, (variant 1) a");

  log_to_file(Info, "Padded union: {*^10}, {>6}", Union<int, char>(10),
              Union<int, char>('a'));
  check("[INFO] Padded union: ****10****,      a");

  log_to_file(Info, "Padded debug union: {*^20?}, {>6?}", Union<int, char>(10),
              Union<int, char>('a'));
  check("[INFO] Padded debug union: ***(variant 0) 10***, (variant 1) a");

  log_to_file(Info, "Goodbye, world!");
  check("[INFO] Goodbye, world!");

  (void)remove("test_logs.txt");
}

int main() {
  run_test("logging", test_logging);
  return yacsl::testing::status() ? EXIT_SUCCESS : EXIT_FAILURE;
}
