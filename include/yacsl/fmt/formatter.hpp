#pragma once

#include "yacsl/containers/nttp_string.hpp"
#include "yacsl/containers/stack_array.hpp"
#include "yacsl/containers/string.hpp"
#include "yacsl/debug/source_location.hpp"
#include "yacsl/fmt/format_string_parser.hpp"
#include "yacsl/fmt/itoa.hpp"
#include "yacsl/fmt/padding.hpp"
#include "yacsl/math/arithmetic.hpp"
#include "yacsl/memory/allocator_type.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/meta/concepts.hpp"
#include "yacsl/meta/declval.hpp"
#include "yacsl/meta/integer_sequence.hpp"
#include "yacsl/meta/qualifiers.hpp"
#include "yacsl/meta/sign.hpp"
#include "yacsl/meta/type_string.hpp"
#include "yacsl/ranges/string_view.hpp"
#include "yacsl/type_aliases.hpp"

namespace yacsl::fmt {

template <typename T> class Formatter {
public:
  constexpr char const* parse(this Formatter& /*self*/,
                              char const* fmt) noexcept {
    return fmt + 2;
  }
  void format(this Formatter const& /*self*/, containers::String* buf,
              T const& value) noexcept {
    *buf += meta::TYPE_STRING<T>;
    *buf += " at ";
    itoa(buf, reinterpret_cast<uptr>(&value), "0123456789abcdef");
  }
};

template <meta::Integral T> class Formatter<T> {
public:
  constexpr char const* parse(this Formatter& self, char const* fmt) noexcept {
    auto parser = FormatStringParser(fmt);
    self._fill  = parser.check_fill();
    self._align = parser.check_align(FormatStringParser::Align::Right);
    self._sign  = parser.check_sign();
    self._is_alternate_form = parser.skip('#');
    self._width             = parser.check_width();
    if (parser.skip('b')) {
      self._type = Type::Binary;
    } else if (parser.skip('B')) {
      self._type = Type::BinaryUpperCase;
    } else if (parser.skip('o')) {
      self._type = Type::Octal;
    } else if (parser.skip('d')) {
      self._type = Type::Decimal;
    } else if (parser.skip('x')) {
      self._type = Type::Hex;
    } else if (parser.skip('X')) {
      self._type = Type::HexUpperCase;
    } else if (parser.skip('c')) {
      self._type = Type::Char;
    } else if (parser.skip('?')) {
      self._type = Type::DebugChar;
    }
    return parser.end_parse();
  }

  void format(this Formatter const& self, containers::String* buf,
              T value) noexcept {
    PaddingOptions opts = {
        .width = self._width,
        .fill  = self._fill,
        .align = self._align,
    };

    switch (self._type) {
    case Type::Binary:
      if (self._is_alternate_form) {
        self.format_with_sign<"01", "0b">(buf, value, opts);
      } else {
        self.format_with_sign<"01", "">(buf, value, opts);
      }
      break;
    case Type::BinaryUpperCase:
      if (self._is_alternate_form) {
        self.format_with_sign<"01", "0B">(buf, value, opts);
      } else {
        self.format_with_sign<"01", "">(buf, value, opts);
      }
      break;
    case Type::Octal:
      if (self._is_alternate_form) {
        self.format_with_sign<"01234567", "0">(buf, value, opts);
      } else {
        self.format_with_sign<"01234567", "">(buf, value, opts);
      }
      break;
    case Type::Decimal:
      [[likely]] self.format_with_sign<"0123456789", "">(buf, value, opts);
      break;
    case Type::Hex:
      if (self._is_alternate_form) {
        self.format_with_sign<"0123456789abcdef", "0x">(buf, value, opts);
      } else {
        self.format_with_sign<"0123456789abcdef", "">(buf, value, opts);
      }
      break;
    case Type::HexUpperCase:
      if (self._is_alternate_form) {
        self.format_with_sign<"0123456789ABCDEF", "0X">(buf, value, opts);
      } else {
        self.format_with_sign<"0123456789ABCDEF", "">(buf, value, opts);
      }
      break;
    case Type::Char:
      if constexpr (sizeof(T) == 1) {
        pad_char(buf, static_cast<char8_t>(value), opts);
      } else if constexpr (sizeof(T) == 2) {
        pad_char(buf, static_cast<char16_t>(value), opts);
      } else {
        pad_char(buf, static_cast<char32_t>(value), opts);
      }
      break;
    case Type::DebugChar:
      if constexpr (sizeof(T) == 1) {
        pad_debug_char(buf, static_cast<char8_t>(value), opts);
      } else if constexpr (sizeof(T) == 2) {
        pad_debug_char(buf, static_cast<char16_t>(value), opts);
      } else {
        pad_debug_char(buf, static_cast<char32_t>(value), opts);
      }
      break;
    default:
      [[unlikely]] break;
    }
  }

private:
  template <containers::NTTPString Charset, containers::NTTPString Prefix>
  void format_with_sign(this Formatter const& self, containers::String* buf,
                        T value, PaddingOptions opts) noexcept {
    switch (self._sign) {
    case FormatStringParser::Sign::Normal:
      [[likely]] format_with_prefix_after_sign<Charset, Prefix, "">(buf, value,
                                                                    opts);
      break;
    case FormatStringParser::Sign::Space:
      format_with_prefix_after_sign<Charset, Prefix, " ">(buf, value, opts);
      break;
    case FormatStringParser::Sign::Plus:
      format_with_prefix_after_sign<Charset, Prefix, "+">(buf, value, opts);
      break;
    default:
      [[unlikely]] break;
    }
  }

public:
  template <containers::NTTPString Charset, containers::NTTPString Prefix,
            containers::NTTPString Plus = "">
  static void format_with_prefix_after_sign(containers::String* buf, T value,
                                            PaddingOptions opts) noexcept {
    if constexpr (meta::UnsignedIntegral<T>) {
      pad_integral<Charset, containers::cat_nttpstrings<Plus, Prefix>>(
          buf, value, opts);
    } else {
      if (value >= 0) {
        pad_integral<Charset, containers::cat_nttpstrings<Plus, Prefix>>(
            buf, static_cast<meta::MakeUnsigned<T>>(value), opts);
      } else {
        pad_integral<Charset, containers::cat_nttpstrings<"-", Prefix>>(
            buf, static_cast<meta::MakeUnsigned<T>>(-value), opts);
      }
    }
  }

private:
  enum class Type : u8 {
    Binary,
    BinaryUpperCase,
    Octal,
    Decimal,
    Hex,
    HexUpperCase,
    Char,
    DebugChar,
  };

  u32  _width    = 0;
  char _fill     = ' ';
  Type _type : 3 = meta::Character<T> ? Type::Char : Type::Decimal;
  FormatStringParser::Align _align : 2 = FormatStringParser::Align::Right;
  FormatStringParser::Sign  _sign : 2  = FormatStringParser::Sign::Normal;
  bool                      _is_alternate_form : 1 = false;
};

template <> class Formatter<bool> {
public:
  constexpr char const* parse(this Formatter& self, char const* fmt) noexcept {
    auto parser = FormatStringParser(fmt);
    self._fill  = parser.check_fill();
    self._align = parser.check_align(FormatStringParser::Align::Right);
    self._width = parser.check_width();
    if (parser.skip('d')) {
      self._type = Type::Numeric;
    }
    parser.skip('s');
    return parser.end_parse();
  }

  void format(this Formatter const& self, containers::String* buf,
              bool value) noexcept {
    using yacsl::ranges::operator""_sv;
    PaddingOptions const opts{
        .width = self._width,
        .fill  = self._fill,
        .align = self._align,
    };
    if (self._type == Type::Alpha) {
      pad_string(buf, value ? "true"_sv : "false"_sv, opts);
    } else {
      pad_char(buf, static_cast<char>('0' + static_cast<int>(value)), opts);
    }
  }

private:
  enum class Type : u8 {
    Alpha,
    Numeric,
  };

  u32                       _width     = 0;
  char                      _fill      = ' ';
  FormatStringParser::Align _align : 2 = FormatStringParser::Align::Right;
  Type                      _type : 1  = Type::Alpha;
};

template <meta::FloatingPoint T> class Formatter<T> {
public:
  constexpr char const* parse(this Formatter& self, char const* fmt) {
    auto parser = FormatStringParser(fmt);
    self._fill  = parser.check_fill();
    self._align = parser.check_align(FormatStringParser::Align::Right);
    self._sign  = parser.check_sign();
    self._width = parser.check_width();
    if (parser.skip('.')) {
      self._precision = parser.check_width();
    }
    if (parser.skip('f')) {
      self._type = Type::General;
    } else if (parser.skip('e')) {
      self._type = Type::Scientific;
    } else if (parser.skip('a')) {
      self._type = Type::Hex;
    }
    parser.skip('g');
    return parser.end_parse();
  }

  void format(this Formatter const& self, containers::String* buf,
              T value) noexcept {
    if (self._align == FormatStringParser::Align::Right) {
      if (value >= 0) {
        pad_integral(buf, static_cast<u64>(value),
                     {
                         .width = self._width -
                                  math::min(self._precision + 1, self._width),
                         .fill  = self._fill,
                         .align = self._align,
                     });
      } else {
        pad_integral<"0123456789", "-">(
            buf, static_cast<u64>(-value),
            {
                .width =
                    self._width - math::min(self._precision + 1, self._width),
                .fill  = self._fill,
                .align = self._align,
            });
      }
      buf->append('.');
      auto const pow10 = math::pow10<T>(self._precision);
      pad_integral(
          buf,
          math::abs(static_cast<i64>(value * pow10) % static_cast<i64>(pow10)),
          {
              .width = self._precision,
              .fill  = '0',
              .align = FormatStringParser::Align::Right,
          });
    }
  }

private:
  enum class Type : u8 {
    General,
    Fixed,
    Scientific,
    Hex,
  };

  u32                       _precision = 2;
  u32                       _width     = 0;
  char                      _fill      = ' ';
  Type                      _type : 2  = Type::General;
  FormatStringParser::Align _align : 2 = FormatStringParser::Align::Right;
  FormatStringParser::Sign  _sign : 2  = FormatStringParser::Sign::Normal;
};

template <typename T> class Formatter<T*> {
public:
  constexpr char const* parse(this Formatter& self, char const* fmt) noexcept {
    auto parser = FormatStringParser(fmt);
    self._fill  = parser.check_fill();
    self._align = parser.check_align(FormatStringParser::Align::Right);
    self._width = parser.check_width();
    return parser.end_parse();
  }

  void format(this Formatter const& self, containers::String* buf,
              T const* ptr) noexcept {
    PaddingOptions const opts{
        .width = self._width,
        .fill  = self._fill,
        .align = self._align,
    };
    pad_integral<"0123456789abcdef", "0x">(buf, reinterpret_cast<uptr>(ptr),
                                           opts);
  }

private:
  u32                       _width     = 0;
  char                      _fill      = ' ';
  FormatStringParser::Align _align : 2 = FormatStringParser::Align::Right;
};

template <meta::Character T, meta::Integral SizeT>
class Formatter<ranges::GenericStringView<T, SizeT>> {
public:
  constexpr char const* parse(this Formatter& self, char const* fmt) noexcept {
    auto parser = FormatStringParser(fmt);
    self._fill  = parser.check_fill();
    self._align = parser.check_align(FormatStringParser::Align::Left);
    self._width = parser.check_width();
    if (parser.skip('?')) {
      self._type = Type::Debug;
    }
    parser.skip('s');
    return parser.end_parse();
  }

  void format(this Formatter const& self, containers::String* buf,
              ranges::GenericStringView<T, SizeT> str) noexcept {
    PaddingOptions const opts{
        .width = self._width,
        .fill  = self._fill,
        .align = self._align,
    };
    if (self._type == Type::Normal) [[likely]] {
      pad_string(buf,
                 ranges::GenericStringView<T>(str.data(),
                                              static_cast<usize>(str.len())),
                 opts);
    } else {
      pad_string<true>(buf,
                       ranges::GenericStringView<T>(
                           str.data(), static_cast<usize>(str.len())),
                       opts);
    }
  }

private:
  enum class Type : u8 {
    Normal,
    Debug,
  };
  u32                       _width     = 0;
  char                      _fill      = ' ';
  FormatStringParser::Align _align : 2 = FormatStringParser::Align::Left;
  Type                      _type : 1  = Type::Normal;
};

template <meta::Character T, meta::Integral SizeT>
class Formatter<ranges::Slice<T, SizeT>> {
public:
  constexpr char const* parse(this Formatter& self, char const* fmt) noexcept {
    return self._impl.parse(fmt);
  }
  void format(this Formatter const& self, containers::String* buf,
              ranges::Slice<T, SizeT> str) noexcept {
    return self._impl.format(buf, {str.data(), str.len()});
  }

private:
  Formatter<ranges::GenericStringView<T, SizeT>> _impl;
};

template <meta::Character T> class Formatter<T*> {
public:
  constexpr char const* parse(this Formatter& self, char const* fmt) noexcept {
    auto parser = FormatStringParser(fmt);
    self._fill  = parser.check_fill();
    self._align = parser.check_align(FormatStringParser::Align::Left);
    self._width = parser.check_width();
    if (parser.skip('?')) {
      self._type = Type::Debug;
    } else if (parser.skip('x')) {
      self._type = Type::Pointer;
    }
    return parser.end_parse();
  }

  void format(this Formatter const& self, containers::String* buf,
              T const* str) noexcept {
    PaddingOptions const opts{
        .width = self._width,
        .fill  = self._fill,
        .align = self._align,
    };
    if (self._type == Type::CString) [[likely]] {
      pad_string(buf, ranges::GenericStringView<T>(str), opts);
    } else if (self._type == Type::Debug) {
      pad_string<true>(buf, ranges::GenericStringView<T>(str), opts);
    } else {
      pad_integral<"0123456789abcdef">(buf, reinterpret_cast<uptr>(str), opts);
    }
  }

private:
  enum class Type : u8 {
    CString,
    Debug,
    Pointer,
  };

  u32                       _width     = 0;
  char                      _fill      = ' ';
  Type                      _type : 2  = Type::CString;
  FormatStringParser::Align _align : 2 = FormatStringParser::Align::Left;
};

template <meta::Character T, usize N, memory::AllocatorType A,
          meta::Integral SizeT>
class Formatter<containers::GenericString<T, N, A, SizeT>> {
public:
  constexpr char const* parse(this Formatter& self, char const* fmt) noexcept {
    return self._impl.parse(fmt);
  }
  void format(this Formatter const& self, containers::String* buf,
              containers::GenericString<T, N, A, SizeT> const& str) noexcept {
    return self._impl.format(buf, str.view());
  }

private:
  Formatter<ranges::GenericStringView<T, SizeT>> _impl;
};

template <meta::Character T, usize N> class Formatter<T[N]> {
public:
  constexpr char const* parse(this Formatter& self, char const* fmt) noexcept {
    return self._impl.parse(fmt);
  }
  void format(this Formatter const& self, containers::String* buf,
              T const (&str)[N]) noexcept {
    return self._impl.format(
        buf, ranges::GenericStringView(static_cast<T const*>(str), N - 1));
  }

private:
  Formatter<ranges::GenericStringView<T>> _impl;
};

template <meta::Character T, usize N> class Formatter<T const[N]> {
public:
  constexpr char const* parse(this Formatter& self, char const* fmt) noexcept {
    return self._impl.parse(fmt);
  }
  void format(this Formatter const& self, containers::String* buf,
              T const (&str)[N]) noexcept {
    return self.Formatter<ranges::GenericStringView<T>>::format(
        buf, ranges::GenericStringView(str, N - 1));
  }

private:
  Formatter<ranges::GenericStringView<T>> _impl;
};

template <meta::RangeLike T> class Formatter<T> {
public:
  constexpr char const* parse(this Formatter& self, char const* fmt) noexcept {
    return self._impl.parse(fmt);
  }

  void format(this Formatter const& self, containers::String* buf,
              T const& range) noexcept {
    *buf += '[';
    auto       iter = range.begin();
    auto const end  = range.end();
    if (iter != end) {
      self._impl.format(buf, *iter);
      ++iter;
      for (; iter != end; ++iter) {
        *buf += ", ";
        self._impl.format(buf, *iter);
      }
    }
    *buf += ']';
  }

private:
  Formatter<meta::RemoveCVRef<decltype(*meta::declval<T>().begin())>> _impl;
};

template <meta::Enum T> class Formatter<T> {
public:
  constexpr char const* parse(this Formatter& self, char const* fmt) noexcept {
    auto parser = FormatStringParser(fmt);
    self._fill  = parser.check_fill();
    self._align = parser.check_align(FormatStringParser::Align::Left);
    self._width = parser.check_width();
    return parser.end_parse();
  }

  void format(this Formatter& self, containers::String* buf, T value) noexcept {
    auto       scalar = static_cast<UnderlyingType>(value);
    auto const u_val  = static_cast<meta::MakeUnsigned<UnderlyingType>>(value);
    PaddingOptions opts = {
        .width = self._width,
        .fill  = self._fill,
        .align = self._align,
    };
    if (u_val < 256) {
      pad_string(buf, TABLE[u_val], opts);
      return;
    }
    pad_integral<"0123456789", containers::NTTPString<CAST_STRING.len()>(
                                   CAST_STRING)>(buf, scalar, opts);
  }

private:
  static constexpr containers::StackArray<char, meta::TYPE_STRING<T>.len() + 2>
      CAST_STRING_ARR = [] {
        containers::StackArray<char, meta::TYPE_STRING<T>.len() + 2> arr{};
        arr[0]             = '(';
        arr[arr.len() - 1] = ')';
        memory::copy(meta::TYPE_STRING<T>.slice(), &arr[1]);
        return arr;
      }();

  static constexpr ranges::StringView CAST_STRING{
      CAST_STRING_ARR.data(),
      CAST_STRING_ARR.len(),
  };

  using UnderlyingType = meta::UnderlyingEnumType<T>;
  template <u32... Values>
  static constexpr containers::StackArray<ranges::StringView, sizeof...(Values)>
  make_table(meta::IntegerSequence<u32, Values...> /*sequence*/) {
    containers::StackArray<ranges::StringView, sizeof...(Values)> ret;
    (..., [&] { ret[Values] = table_entry<T(Values)>(); }());
    return ret;
  }

  template <T Value> static constexpr ranges::StringView table_entry_pretty() {
    return __PRETTY_FUNCTION__;
  }

  static constexpr usize TABLE_ENTRY_OFFSET_FROM_BEGIN = [] -> usize {
    constexpr ranges::StringView pretty =
        table_entry_pretty<static_cast<T>(0)>();
    constexpr ranges::StringView to_find = "Value = ";
    for (char const* it = pretty.begin(); it < pretty.end() - to_find.len();
         ++it) {
      for (usize i = 0;; ++i) {
        if (i == to_find.len()) {
          using ranges::operator""_sv;
          return static_cast<usize>(it - pretty.begin()) + i -
                 "_pretty"_sv.len();
        }
        if (it[i] != to_find[i]) {
          break;
        }
      }
    }
    return 0;
  }();

  static constexpr usize TABLE_ENTRY_OFFSET_FROM_END = [] -> usize {
    constexpr ranges::StringView pretty =
        table_entry_pretty<static_cast<T>(0)>();
    usize templates = 0;
    for (usize i = TABLE_ENTRY_OFFSET_FROM_BEGIN; i < pretty.len(); ++i) {
      if (pretty[i] == '<') {
        ++templates;
      } else if (pretty[i] == '>') {
        --templates;
      }
      if (templates > 0) {
        continue;
      }
      if (pretty[i] == ',' || pretty[i] == ';' || pretty[i] == ']') {
        return pretty.len() - i;
      }
    }
    return pretty.len();
  }();

  template <T Value> static constexpr ranges::StringView table_entry() {
    constexpr ranges::StringView pretty = __PRETTY_FUNCTION__;
    return {pretty.begin() + TABLE_ENTRY_OFFSET_FROM_BEGIN,
            pretty.end() - TABLE_ENTRY_OFFSET_FROM_END};
  }

  static constexpr containers::StackArray<ranges::StringView, 256> TABLE =
      make_table(meta::IntegerSequenceToN<u32, 256>{});

private:
  u32                       _width     = 0;
  char                      _fill      = ' ';
  FormatStringParser::Align _align : 2 = FormatStringParser::Align::Left;
};

template <> class Formatter<debug::SourceLocation> {
public:
  constexpr char const* parse(this Formatter& self, char const* fmt) noexcept {
    return self._impl.parse(fmt);
  }

  void format(this Formatter& self, containers::String* buf,
              debug::SourceLocation const& location) noexcept {
    self._impl.format(buf, containers::String(location.file) + ":" +
                               itoa(location.line) + " in " +
                               location.function);
  }

private:
  Formatter<containers::String> _impl;
};

} // namespace yacsl::fmt
