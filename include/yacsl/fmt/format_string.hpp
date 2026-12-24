#pragma once

#include "yacsl/containers/stack_array.hpp"
#include "yacsl/containers/string.hpp"
#include "yacsl/containers/tuple.hpp"
#include "yacsl/debug/_extern_functions.hpp"
#include "yacsl/debug/source_location.hpp"
#include "yacsl/fmt/formatter.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/meta/integer_sequence.hpp"
#include "yacsl/meta/qualifiers.hpp"
#include "yacsl/ranges/string_view.hpp"
#include "yacsl/type_aliases.hpp"

namespace yacsl::fmt::detail {

template <typename Indices, typename... Args> class FormatStringImpl;
template <usize... Indices, typename... Args>
class FormatStringImpl<meta::IndexSequence<Indices...>, Args...> {
public:
  consteval FormatStringImpl(
      char const*           fmt,
      debug::SourceLocation location = debug::SourceLocation::current())
      : _location(location) {
    (..., [&] {
      char const* segment_begin = fmt;
      for (; *fmt != '{'; ++fmt) {
        if (*fmt == '\0') {
          debug::detail::extern_log_error(
              "Too few format specifiers for the argument count.");
        }
      }
      _segments[Indices] = {segment_begin, fmt};
      fmt                = _formatters.template get<Indices>().parse(fmt);
    }());

    char const* segment_begin = fmt;
    for (; *fmt != '\0'; ++fmt) {
      if (*fmt == '{') {
        debug::detail::extern_log_error(
            "Too many format specifiers for the arguments count.");
      }
    }
    _segments[sizeof...(Args)] = {segment_begin, fmt};
  }

  template <typename... FmtArgs>
  static void format_to(containers::String* buf, FormatStringImpl const& fmt,
                        FmtArgs&&... args) {
    (..., [&] {
      *buf += fmt._segments[Indices];
      fmt._formatters.template get<Indices>().format(
          buf, memory::forward<FmtArgs>(args));
    }());
    *buf += fmt._segments[sizeof...(Args)];
  }

  [[nodiscard]] constexpr debug::SourceLocation const&
  source_location(this FormatStringImpl const& self) noexcept {
    return self._location;
  }

public:
  using TypeIdentity = FormatStringImpl;

private:
  mutable containers::Tuple<Formatter<Args>...> _formatters;

  containers::StackArray<ranges::StringView, sizeof...(Args) + 1> _segments;

  debug::SourceLocation _location;
};

template <> class FormatStringImpl<meta::IndexSequence<>> {
public:
  consteval FormatStringImpl(
      char const*           msg,
      debug::SourceLocation location = debug::SourceLocation::current())
      : _location(location), _msg{msg} {}

  static void format_to(containers::String* buf, FormatStringImpl const& fmt) {
    *buf += fmt._msg;
  }

  [[nodiscard]] constexpr debug::SourceLocation const&
  source_location(this FormatStringImpl const& self) noexcept {
    return self._location;
  }

public:
  using TypeIdentity = FormatStringImpl;

private:
  debug::SourceLocation _location;
  ranges::StringView    _msg;
};

} // namespace yacsl::fmt::detail

namespace yacsl::fmt {

template <typename... Args>
using FormatString =
    detail::FormatStringImpl<meta::IndexSequenceToN<sizeof...(Args)>,
                             meta::RemoveCVRef<Args>...>::TypeIdentity;

template <typename... Args>
void format_to(containers::String* buf, FormatString<Args...> const& fmt,
               Args&&... args) {
  FormatString<Args...>::format_to(buf, fmt, memory::forward<Args>(args)...);
}

template <typename... Args>
containers::String format(FormatString<Args...> const& fmt, Args&&... args) {
  containers::String buf;
  FormatString<Args...>::format_to(&buf, fmt, memory::forward<Args>(args)...);
  return buf;
}

} // namespace yacsl::fmt
