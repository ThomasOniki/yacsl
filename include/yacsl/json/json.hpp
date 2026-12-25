#pragma once

#include "yacsl/containers/hash.hpp"
#include "yacsl/containers/hash_map.hpp"
#include "yacsl/containers/result.hpp"
#include "yacsl/containers/stack_array.hpp"
#include "yacsl/containers/string.hpp"
#include "yacsl/containers/union.hpp"
#include "yacsl/containers/vector.hpp"
#include "yacsl/fmt/atoi.hpp"
#include "yacsl/fmt/formatter.hpp"

namespace yacsl {

namespace json {

struct Null {
  constexpr bool operator==(this Null, Null) = default;
};

template <typename A = memory::MainArenaAllocator, typename SizeT = usize>
using String = containers::GenericString<char, 0, A, SizeT>;

template <typename A = memory::MainArenaAllocator, typename SizeT = usize>
struct Value {
  using String = containers::GenericString<char, 0, A, SizeT>;
  using Array  = containers::Vector<Value, 0, A, SizeT>;
  using Object =
      containers::HashMap<String, Value, 0, A, containers::Hash<String>, SizeT>;

  using Union = containers::Union<String, f64, Array, Object, bool, Null>;

  Union data;

  constexpr bool operator==(this Value const&, Value const&) = default;
};

template <typename A = memory::MainArenaAllocator, typename SizeT = usize>
using Object = containers::HashMap<String<A, SizeT>, Value<A, SizeT>, 0, A,
                                   containers::Hash<String<A, SizeT>>, SizeT>;
template <typename A = memory::MainArenaAllocator, typename SizeT = usize>
using Array = containers::Vector<Value<A, SizeT>, 0, A, SizeT>;

} // namespace json

namespace fmt {

template <typename A, typename SizeT> class Formatter<json::Value<A, SizeT>> {
public:
  constexpr char const* parse(this Formatter& self, char const* fmt) noexcept {
    return self._impl.parse(fmt);
  }

  using Value = json::Value<A, SizeT>;

  void format(this Formatter const& self, containers::String* buf,
              Value const& value) noexcept {
    self._impl.format(buf, value.data);
  }

private:
  Formatter<typename Value::Union> _impl;
};

} // namespace fmt

namespace json {

enum class ParseError : u8 {
  FileOpenFailed,
  TrailingComma,
  Truncated,
  InvalidEscape,
  LeadingZero,
  ExpectedLBrace,
  ExpectedColon,
  ExpectedLBracket,
  ExpectedQuote,
  ExpectedDigit,
  ExpectedComma,
  ExpectedBackslash,
  ExpectedValue,
  TrailingCharacters,
};

template <typename SizeT>
static constexpr ranges::GenericStringView<char, SizeT> WHITESPACE = " \n\r\t";

template <typename A = memory::MainArenaAllocator, typename SizeT = usize>
constexpr containers::Result<Value<A, SizeT>, ParseError>
parse_value(ranges::GenericStringView<char, SizeT>* json) noexcept;

template <typename A = memory::MainArenaAllocator, typename SizeT = usize>
constexpr containers::Result<Value<A, SizeT>, ParseError>
parse(ranges::GenericStringView<char, SizeT> json) noexcept {
  json.remove_leading_chars_in_set(WHITESPACE<SizeT>);
  auto parsed = parse_value(&json);
  if (parsed.is_error()) [[unlikely]] {
    return parsed.error_unchecked();
  }
  json.remove_trailing_chars_in_set(WHITESPACE<SizeT>);
  if (json.len() > 0) [[unlikely]] {
    return ParseError::TrailingCharacters;
  }
  return parsed.value_unchecked();
}

template <typename A = memory::MainArenaAllocator, typename SizeT = usize>
constexpr containers::Result<String<A, SizeT>, ParseError>
parse_escape(ranges::GenericStringView<char, SizeT>* json) noexcept {
  auto old_json = *json;
  if (json->len() == 0) {
    return ParseError::Truncated;
  }
  if (json->remove_first() != '\\') {
    *json = old_json;
    return ParseError::ExpectedDigit;
  }
  if (json->len() == 0) {
    return ParseError::Truncated;
  }

  char chr = json->remove_first();
  switch (chr) {
  case '\"':
    return String<A, SizeT>("\"");
  case '\\':
    return String<A, SizeT>("\\");
  case '/':
    return String<A, SizeT>("/");
  case 'b':
    return String<A, SizeT>("\b");
  case 'f':
    return String<A, SizeT>("\f");
  case 'n':
    return String<A, SizeT>("\n");
  case 'r':
    return String<A, SizeT>("\r");
  case 't':
    return String<A, SizeT>("\t");
  case 'u': {
    if (json->len() < 4) [[unlikely]] {
      *json = old_json;
      return ParseError::InvalidEscape;
    }
    auto hex = json->remove_prefix(4);

    containers::StackArray<int, 4> hexits = {};
    for (u32 i = 0; i < 4; ++i) {
      chr = hex[i];
      if (chr >= '0' && chr < '9') [[likely]] {
        hexits[i] = chr - '0';
      } else if (chr >= 'A' && chr <= 'F') {
        hexits[i] = 10 + chr - 'A';
      } else if (chr >= 'a' && chr <= 'f') {
        hexits[i] = 10 + chr - 'a';
      } else [[unlikely]] {
        *json = old_json;
        return ParseError::InvalidEscape;
      }
    };
    String<A, SizeT> buf;
    fmt::write_char(&buf, static_cast<char16_t>(hexits[0] * 0x1000 +
                                                hexits[1] * 0x100 +
                                                hexits[2] * 0x10 + hexits[3]));
    return buf;
  } break;
  [[unlikely]] default:
    *json = old_json;
    return ParseError::InvalidEscape;
  }
}

template <typename A = memory::MainArenaAllocator, typename SizeT = usize>
constexpr containers::Result<typename Value<A, SizeT>::String, ParseError>
parse_string(ranges::GenericStringView<char, SizeT>* json) noexcept {
  auto old_json = *json;

  if (json->len() == 0) [[unlikely]] {
    return ParseError::Truncated;
  }
  if (json->first() != '"') [[unlikely]] {
    return ParseError::ExpectedQuote;
  }
  json->remove_first();

  String<A, SizeT> str;
  while (json->first() != '"') {
    if (json->len() == 0) [[unlikely]] {
      *json = old_json;
      return ParseError::Truncated;
    }
    char chr = json->first();
    if (chr == '\\') {
      auto parsed = parse_escape(json);
      if (parsed.is_error()) [[unlikely]] {
        *json = old_json;
        return parsed.error_unchecked();
      }
      str += parsed.value_unchecked();
    } else {
      str += chr;
      json->remove_first();
    }
  }

  json->remove_first();

  return str;
}

template <typename T = u32, typename A = memory::MainArenaAllocator,
          typename SizeT = usize>
constexpr containers::Result<T, ParseError>
parse_unsigned(ranges::GenericStringView<char, SizeT>* json) noexcept {
  auto old_json = *json;

  if (json->len() == 0) [[unlikely]] {
    return ParseError::Truncated;
  }

  ranges::StringView digits = "0123456789";

  if (!digits.contains(json->first())) [[unlikely]] {
    return ParseError::ExpectedDigit;
  }
  T num = static_cast<T>(json->remove_first() - '0');

  if (json->len() == 0) {
    return num;
  }
  if (num == 0 && digits.contains(json->first())) {
    *json = old_json;
    return ParseError::LeadingZero;
  }

  while (digits.contains(json->first()) && json->len() > 0) {
    num *= 10;
    num += static_cast<T>(json->remove_first() - '0');
  }

  return num;
}

template <typename T = i32, typename A = memory::MainArenaAllocator,
          typename SizeT = usize>
constexpr containers::Result<T, ParseError>
parse_signed(ranges::GenericStringView<char, SizeT>* json) noexcept {
  auto old_json = *json;
  bool negative = json->remove_prefix("-");
  auto parsed   = parse_unsigned<T, A, SizeT>(json);
  if (parsed.is_error()) [[unlikely]] {
    *json = old_json;
    return parsed.error_unchecked();
  }
  T num = parsed.value_unchecked();
  return negative ? static_cast<T>(-num) : num;
}

template <typename T = f64, typename A = memory::MainArenaAllocator,
          typename SizeT = usize>
constexpr containers::Result<T, ParseError>
parse_number(ranges::GenericStringView<char, SizeT>* json) noexcept {
  auto old_json = *json;

  bool negative   = json->remove_prefix("-");
  auto parsed_int = parse_unsigned<T, A, SizeT>(json);
  if (parsed_int.is_error()) [[unlikely]] {
    *json = old_json;
    return parsed_int.error_unchecked();
  }

  T num = parsed_int.value_unchecked();
  if (json->len() == 0 ||
      (json->first() != '.' && json->first() != 'e' && json->first() != 'E')) {
    return negative ? static_cast<T>(-num) : num;
  }

  ranges::StringView digits = "0123456789";

  T mul = 1;
  if (json->first() == '.') {
    json->remove_first();

    if (json->len() == 0) {
      *json = old_json;
      return ParseError::Truncated;
    }

    if (!digits.contains(json->first())) {
      *json = old_json;
      return ParseError::ExpectedDigit;
    }

    while (digits.contains(json->first()) && json->len() > 0) {
      mul /= 10;
      num += static_cast<T>((json->remove_first() - '0')) * mul;
    }
  }

  num = negative ? static_cast<T>(-num) : num;

  if (json->len() == 0 || (json->first() != 'e' && json->first() != 'E')) {
    return num;
  }
  json->remove_first();

  auto parsed_exponent = parse_signed<i32, A, SizeT>(json);
  if (parsed_exponent.is_error()) [[unlikely]] {
    *json = old_json;
    return parsed_exponent.error_unchecked();
  }
  return static_cast<T>(num *
                        math::pow10<T>(parsed_exponent.value_unchecked()));
}

template <typename A = memory::MainArenaAllocator, typename SizeT = usize>
constexpr containers::Result<Object<A, SizeT>, ParseError>
parse_object(ranges::GenericStringView<char, SizeT>* json) noexcept {
  auto old_json = *json;

  if (json->len() == 0) {
    return ParseError::Truncated;
  }
  if (!json->remove_prefix("{")) {
    return ParseError::ExpectedLBrace;
  }
  auto obj = Object<A, SizeT>(10);

  json->remove_leading_chars_in_set(WHITESPACE<SizeT>);

  for (;;) {
    auto parsed_key = parse_string(json);
    if (parsed_key.is_error()) [[unlikely]] {
      *json = old_json;
      return parsed_key.error_unchecked();
    }

    json->remove_leading_chars_in_set(WHITESPACE<SizeT>);
    if (!json->remove_prefix(":")) [[unlikely]] {
      *json = old_json;
      return ParseError::ExpectedColon;
    }
    json->remove_leading_chars_in_set(" \n\r\t");

    auto parsed_value = parse_value<A, SizeT>(json);
    if (parsed_value.is_error()) [[unlikely]] {
      *json = old_json;
      return parsed_value.error_unchecked();
    }

    obj.insert(memory::move(parsed_key.value_unchecked()),
               memory::move(parsed_value.value_unchecked()));

    json->remove_leading_chars_in_set(WHITESPACE<SizeT>);

    if (!json->remove_prefix(",")) {
      if (json->remove_prefix("}")) {
        return obj;
      }
      *json = old_json;
      return ParseError::ExpectedComma;
    }

    json->remove_leading_chars_in_set(WHITESPACE<SizeT>);

    if (json->first() == '}') [[unlikely]] {
      *json = old_json;
      return ParseError::TrailingComma;
    }
  }

  return obj;
}

template <typename A = memory::MainArenaAllocator, typename SizeT = usize>
constexpr containers::Result<Array<A, SizeT>, ParseError>
parse_array(ranges::GenericStringView<char, SizeT>* json) noexcept {
  auto old_json = *json;

  if (json->len() == 0) [[unlikely]] {
    return ParseError::Truncated;
  }
  if (!json->remove_prefix("[")) {
    return ParseError::ExpectedLBracket;
  }

  Array<A, SizeT> arr;

  json->remove_leading_chars_in_set(WHITESPACE<SizeT>);

  if (json->remove_prefix("]")) {
    return arr;
  }

  for (;;) {
    auto parsed_value = parse_value(json);
    if (parsed_value.is_error()) [[unlikely]] {
      *json = old_json;
      return parsed_value.error_unchecked();
    }
    arr.push(parsed_value.value_unchecked());

    json->remove_leading_chars_in_set(WHITESPACE<SizeT>);

    if (json->len() == 0) [[unlikely]] {
      *json = old_json;
      return ParseError::Truncated;
    }

    if (!json->remove_prefix(",")) {
      if (json->remove_prefix("]")) {
        return arr;
      }
      *json = old_json;
      return ParseError::ExpectedComma;
    }

    json->remove_leading_chars_in_set(WHITESPACE<SizeT>);

    if (json->first() == ']') [[unlikely]] {
      *json = old_json;
      return ParseError::TrailingComma;
    }
  }
}

template <typename A, typename SizeT>
constexpr containers::Result<Value<A, SizeT>, ParseError>
parse_value(ranges::GenericStringView<char, SizeT>* json) noexcept {
  if (json->first() == '"') {
    auto parsed = parse_string(json);
    if (parsed.is_error()) [[unlikely]] {
      return parsed.error_unchecked();
    }
    return Value<A, SizeT>(parsed.value_unchecked());
  }
  if (ranges::StringView("0123456789-").contains(json->first())) {
    auto parsed = parse_number(json);
    if (parsed.is_error()) [[unlikely]] {
      return parsed.error_unchecked();
    }
    return Value<A, SizeT>(parsed.value_unchecked());
  }
  if (json->first() == '{') {
    auto parsed = parse_object(json);
    if (parsed.is_error()) [[unlikely]] {
      return parsed.error_unchecked();
    }
    return Value<A, SizeT>(parsed.value_unchecked());
  }
  if (json->first() == '[') {
    auto parsed = parse_array(json);
    if (parsed.is_error()) [[unlikely]] {
      return parsed.error_unchecked();
    }
    return Value<A, SizeT>(parsed.value_unchecked());
  }
  if (json->remove_prefix("true")) {
    return Value<A, SizeT>(true);
  }
  if (json->remove_prefix("false")) {
    return Value<A, SizeT>(false);
  }
  if (json->remove_prefix("null")) {
    return Value<A, SizeT>(Null{});
  }
  return ParseError::ExpectedValue;
}

} // namespace json

} // namespace yacsl
