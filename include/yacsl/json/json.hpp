#pragma once

#include "yacsl/containers/hash.hpp"
#include "yacsl/containers/hash_map.hpp"
#include "yacsl/containers/result.hpp"
#include "yacsl/containers/string.hpp"
#include "yacsl/containers/union.hpp"
#include "yacsl/containers/vector.hpp"
#include "yacsl/fmt/atoi.hpp"

namespace yacsl::json {

struct Null {};

template <typename A = memory::MainArenaAllocator, typename SizeT = usize>
using String = containers::GenericString<char, 0, A, SizeT>;

template <typename A = memory::MainArenaAllocator, typename SizeT = usize>
struct Value {
  using String = containers::GenericString<char, 0, A, SizeT>;
  using Array  = containers::Vector<Value, 0, A, SizeT>;
  using Object =
      containers::HashMap<String, Value, 0, A, containers::Hash<String>, SizeT>;

  containers::Union<String, f64, Array, Object, bool, Null> data;
};

template <typename A = memory::MainArenaAllocator, typename SizeT = usize>
using Object = containers::HashMap<String<A, SizeT>, Value<A, SizeT>, 0, A,
                                   containers::Hash<String<A, SizeT>>, SizeT>;
template <typename A = memory::MainArenaAllocator, typename SizeT = usize>
using Array = containers::Vector<Value<A, SizeT>, 0, A, SizeT>;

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
};

static constexpr ranges::GenericStringView<char> WHITESPACE = " \n\r\t";

template <typename A = memory::MainArenaAllocator, typename SizeT = usize>
constexpr containers::Result<Object<A, SizeT>, ParseError>
parse_object(ranges::GenericStringView<char, SizeT>* json) noexcept {
  if (json->len() == 0) {
    return ParseError::Truncated;
  }
  if (json->remove_first() != '{') {
    return ParseError::ExpectedLBrace;
  }
  Object<A, SizeT> obj;

  json->remove_leading_chars_in_set(WHITESPACE);

  for (;;) {
    auto parsed_key = parse_string(json);
    if (parsed_key.is_error()) [[unlikely]] {
      return parsed_key.error_unchecked();
    }

    json->remove_leading_chars_in_set(WHITESPACE);
    if (!json->remove_prefix(":")) [[unlikely]] {
      return ParseError::ExpectedColon;
    }
    json->remove_leading_chars_in_set(" \n\r\t");

    auto parsed_value = parse_value<A, SizeT>(json);
    if (parsed_value.is_error()) [[unlikely]] {
      return parsed_value.value_unchecked();
    }

    obj.insert(memory::move(parsed_key.value_unchecked()),
               memory::move(parsed_value.value_unchecked()));

    json->remove_leading_chars_in_set(WHITESPACE);

    if (json->first() != ',') {
      if (json->first() == '}') {
        return obj;
      }
      return ParseError::ExpectedComma;
    }

    json->remove_leading_chars_in_set(WHITESPACE);

    if (json->first() == '}') [[unlikely]] {
      return ParseError::TrailingComma;
    }
  }

  return obj;
}

template <typename A = memory::MainArenaAllocator, typename SizeT = usize>
constexpr containers::Result<Array<A, SizeT>, ParseError>
parse_array(ranges::GenericStringView<char, SizeT>* json) noexcept {
  if (json->len() == 0) [[unlikely]] {
    return ParseError::Truncated;
  }
  if (json->remove_first() != '[') {
    return ParseError::ExpectedLBracket;
  }

  Array<A, SizeT> arr;

  json->remove_leading_chars_in_set(WHITESPACE);

  for (;;) {
    auto parsed_value = parse_value(json);
    if (parsed_value.is_error()) [[unlikely]] {
      return parsed_value.error_unchecked();
    }
    arr.push(parsed_value.value_unchecked());

    json->remove_leading_chars_in_set(WHITESPACE);

    if (json->len() == 0) [[unlikely]] {
      return ParseError::Truncated;
    }

    if (json->first() != ',') {
      if (json->first() == ']') {
        return arr;
      }
      return ParseError::ExpectedComma;
    }

    json->remove_leading_chars_in_set(WHITESPACE);

    if (json->first() == ']') [[unlikely]] {
      return ParseError::TrailingComma;
    }
  }
}

template <typename A = memory::MainArenaAllocator, typename SizeT = usize>
constexpr containers::Result<Value<A, SizeT>, ParseError>
parse_value(ranges::GenericStringView<char, SizeT>* json) noexcept {
  if (json->first() == '"') {
    auto parsed = parse_string(json);
    if (parsed.is_error()) [[unlikely]] {
      return parsed.error_unchecked();
    }
    return parsed.value_unchecked();
  }
  if (ranges::StringView("0123456789-").contains(json->first())) {
    auto parsed = parse_number(json);
    if (parsed.is_error()) [[unlikely]] {
      return parsed.error_unchecked();
    }
    return parsed.value_unchecked();
  }
  if (json->first() == '{') {
    auto parsed = parse_object(json);
    if (parsed.is_error()) [[unlikely]] {
      return parsed.error_unchecked();
    }
    return parsed.value_unchecked();
  }
  if (json->first() == '[') {
    auto parsed = parse_array(json);
    if (parsed.is_error()) [[unlikely]] {
      return parsed.error_unchecked();
    }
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
  typename Value<A, SizeT>::String str;
  for (char chr = json->remove_first(); chr != '"';
       chr      = json->remove_first()) {
    if (json->len() == 0) [[unlikely]] {
      *json = old_json;
      return ParseError::Truncated;
    }
    if (chr == '\\') {
      chr = json->remove_first();
      if (json->len() == 0) [[unlikely]] {
        *json = old_json;
        return ParseError::Truncated;
      }
      switch (chr) {
      case '\"':
        str += '\"';
        break;
      case '\\':
        str += '\\';
        break;
      case '/':
        str += '/';
        break;
      case 'b':
        str += '\b';
        break;
      case 'f':
        str += '\f';
        break;
      case 'n':
        str += '\n';
        break;
      case 'r':
        str += '\r';
        break;
      case 't':
        str += '\t';
        break;
      case 'u': {
        if (json->len() <= 4) [[unlikely]] {
          *json = old_json;
          return ParseError::Truncated;
        }
        auto hex     = json->remove_prefix(4);
        auto fromhex = [](char chr) {
          if (chr >= '0' && chr < '9') [[likely]] {
            return chr - '0';
          }
          if (chr >= 'A' && chr <= 'F') {
            return 10 + chr - 'A';
          }
          if (chr >= 'a' && chr <= 'f') {
            return 10 + chr - 'a';
          }
          return -1;
        };
        int ch0 = fromhex(hex[0]);
        int ch1 = fromhex(hex[1]);
        int ch2 = fromhex(hex[2]);
        int ch3 = fromhex(hex[3]);
        if (ch0 == -1 || ch1 == -1 || ch2 == -1 || ch3 == -1) {
          *json = old_json;
          return ParseError::InvalidEscape;
        }
        fmt::write_char(&str, static_cast<char16_t>(ch0 * 0x1000 + ch1 * 0x100 +
                                                    ch2 * 0x10 + ch3));
      } break;
      [[unlikely]] default:
        *json = old_json;
        return ParseError::InvalidEscape;
      }
    } else {
      str += chr;
    }
  }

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
  T num = json->remove_first() - '0';

  if (json->len() == 0) {
    return num;
  }
  if (num == 0 && digits.contains(json->first())) {
    *json = old_json;
    return ParseError::LeadingZero;
  }

  while (digits.contains(json->first()) && json->len() > 0) {
    num *= 10;
    num += json->remove_first() - '0';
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
      num += (json->remove_first() - '0') * mul;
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

} // namespace yacsl::json
