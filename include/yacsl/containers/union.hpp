#pragma once

#include "yacsl/containers/option.hpp"
#include "yacsl/containers/stack_array.hpp"
#include "yacsl/debug/assert.hpp"
#include "yacsl/fmt/formatter.hpp"
#include "yacsl/math/arithmetic.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/meta/conditional.hpp"
#include "yacsl/meta/declval.hpp"
#include "yacsl/meta/limits.hpp"
#include "yacsl/meta/pack.hpp"
#include "yacsl/meta/qualifiers.hpp"
#include "yacsl/meta/same_as.hpp"
#include "yacsl/meta/type_string.hpp"
#include "yacsl/type_aliases.hpp"
#include "yacsl/utils/nil.hpp"

namespace yacsl {

namespace containers {

template <typename... Ts>
  requires(... && (!meta::ReferenceType<Ts> && meta::MutableType<Ts>)) &&
          (... && !meta::OneOf<Ts, utils::Nil, void>)
class Union {
public:
  constexpr Union(utils::Nil /*nil*/) noexcept {}

  template <typename T>
  constexpr Union(T&& value) noexcept
    requires(... || meta::SameAs<meta::RemoveCVRef<T>, Ts>)
  {
    emplace<meta::RemoveCVRef<T>>(memory::forward<T>(value));
  }

  template <usize I, typename... Args>
  constexpr auto& emplace(this Union& self, Args&&... args) noexcept {
    self.visit([&]<typename T>(T const& value) { value.~T(); });
    self._index = I;
    auto ptr    = reinterpret_cast<Ts...[I]*>(self._bytes.data());
    memory::construct_at(ptr, memory::forward<Args>(args)...);
    return *ptr;
  }

  template <typename T, typename... Args>
  constexpr auto&& emplace(this Union& self, Args&&... args) noexcept
    requires meta::no_duplicates<Ts...> && meta::OneOf<T, Ts...>
  {
    return self.emplace<meta::first_type_index<T, Ts...>>(
        memory::forward<Args>(args)...);
  }

  template <usize I, typename... Args>
  [[nodiscard]] static constexpr Union create(Args&&... args) noexcept {
    Union ret = utils::NIL;
    ret.emplace<I>(memory::forward<Args>(args)...);
    return ret;
  }

  template <typename T, typename... Args>
  [[nodiscard]] static constexpr Union create(Args&&... args) noexcept
    requires meta::no_duplicates<Ts...> && meta::OneOf<T, Ts...>
  {
    Union ret = utils::NIL;
    ret.emplace<T>(memory::forward<Args>(args)...);
    return ret;
  }

  ~Union() noexcept {
    visit([]<typename T>(T const& value) { value.~T(); });
  }

  constexpr Union(Union const& other) noexcept : _index(other._index) {
    visit([&]<typename T>(T& value) {
      T const& other_value = *reinterpret_cast<T const*>(other._bytes.data());
      memory::construct_at(&value, other_value);
    });
  }
  constexpr Union(Union&& other) noexcept : _index(other._index) {
    visit([&]<typename T>(T& value) {
      T&& other_value =
          memory::move(*reinterpret_cast<T*>(other._bytes.data()));
      memory::construct_at(&value, memory::move(other_value));
      other_value.~T();
    });
    other._index = static_cast<IndexMemberType>(meta::Limits<usize>::MAX);
  }

  constexpr Union& operator=(this Union& self, Union const& other) noexcept {
    if (&self == &other) {
      return self;
    }
    self.visit([]<typename T>(T const& value) { value.~T(); });
    self._index = other._index;
    self.visit([&]<typename T>(T& value) {
      T const& other_value = *reinterpret_cast<T const*>(other._bytes.data());
      memory::construct_at(&value, other_value);
    });
    return self;
  }
  constexpr Union& operator=(this Union& self, Union&& other) noexcept {
    self.visit([]<typename T>(T const& value) { value.~T(); });
    self._index = other._index;
    self.visit([&]<typename T>(T& value) {
      T&& other_value =
          memory::move(*reinterpret_cast<T*>(other._bytes.data()));
      memory::construct_at(&value, memory::move(other_value));
      other_value.~T();
    });
    other._index = static_cast<IndexMemberType>(meta::Limits<usize>::MAX);
    return self;
  }

  template <typename T>
  constexpr Union& operator=(this Union& self, T&& value) noexcept
    requires(... || meta::SameAs<meta::RemoveCVRef<T>, Ts>)
  {
    self.emplace<meta::RemoveCVRef<T>>(memory::forward<T>(value));
    return self;
  }

  constexpr Union& operator=(this Union& self, utils::Nil /*nil*/) noexcept {
    self.visit([]<typename T>(T const& value) { value.~T(); });
    self._index = meta::Limits<IndexMemberType>::MAX;
    return self;
  }

  [[nodiscard]] constexpr usize index(this Union const& self) noexcept {
    return self._index;
  }

  template <typename Self, typename F>
  constexpr void visit(this Self&& self, F&& func) noexcept
    requires meta::all_same<void, decltype(func(meta::declval<Ts>()))...>
  {
    usize index = 0;
    (..., [&] {
      if (index++ == self._index) {
        auto* bytes = memory::forward<Self>(self)._bytes.data();
        using Ptr   = meta::CopyCV<Self, Ts>*;
        Ptr ptr     = reinterpret_cast<Ptr>(bytes);
        using Ref   = meta::CopyCVRef<Self&&, Ts>;
        memory::forward<F>(func)(memory::forward<Ref>(*ptr));
      }
    }());
  }

  template <typename Self, typename F>
  constexpr auto visit_option(this Self&& self, F&& func) noexcept
    requires meta::all_same<decltype(func(meta::declval<Ts>()))...>
  {
    using R                = decltype(func(meta::declval<Ts...[0]>()));
    Option<R> return_value = utils::NIL;
    // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
    memory::forward<Self>(self).visit([&]<typename T>(T&& value) {
      return_value.emplace(memory::forward<F>(func)(memory::forward<T>(value)));
    });
    return return_value;
  }

  template <typename Self, typename F>
  constexpr auto visit(this Self&& self, F&& func) noexcept
      -> decltype(func(meta::declval<Ts...[0]>())) {
    return memory::forward<Self>(self)
        .visit_option(memory::forward<F>(func))
        .value();
  }

  template <typename Self, typename F>
  constexpr auto visit_unchecked(this Self&& self, F&& func) noexcept
      -> decltype(func(meta::declval<Ts...[0]>())) {
    return memory::forward<Self>(self)
        .visit_option(memory::forward<F>(func))
        .value_unchecked();
  }

  template <usize I, typename Self>
  constexpr auto&& get(this Self&& self) noexcept {
    debug::assert_eq(self._index, I, "{} is not expected value {}",
                     meta::TYPE_STRING<Union>, I);
    auto ptr = reinterpret_cast<meta::CopyCV<Self, Ts...[I]>*>(
        memory::forward<Self>(self)._bytes.data());
    return memory::forward<meta::CopyCVRef<Self&&, Ts...[I]>>(*ptr);
  }

  template <usize I, typename Self>
  constexpr auto&& get_unchecked(this Self&& self) noexcept {
    debug::assume_ifdef_ndebug(self._index == I);
    return memory::forward<meta::CopyCVRef<Self&&, Ts...[I]>>(
        memory::forward<Self>(self).template get<I>());
  }

  template <usize I, typename Self>
  constexpr auto get_option(this Self&& self) noexcept
      -> containers::Option<meta::CopyCVRef<Self&&, Ts... [I]>> {
        if (self._index != I) [[unlikely]] {
          return utils::NIL;
        }
        auto ptr = reinterpret_cast<meta::CopyCV<Self, Ts...[I]>*>(
            memory::forward<Self>(self)._bytes.data());
        return memory::forward<meta::CopyCVRef<Self&&, Ts...[I]>>(*ptr);
      }

  template <typename T, typename Self>
  constexpr auto&& get(this Self&& self) noexcept
    requires meta::no_duplicates<Ts...> && meta::OneOf<T, Ts...>
  {
    return memory::forward<Self>(self)
        .template get<meta::first_type_index<T, Ts...>>();
  }
  template <typename T, typename Self>
  constexpr auto&& get_unchecked(this Self&& self) noexcept
    requires meta::no_duplicates<Ts...> && meta::OneOf<T, Ts...>
  {
    return memory::forward<Self>(self)
        .template get_unchecked<meta::first_type_index<T, Ts...>>();
  }
  template <typename T, typename Self>
  constexpr auto get_option(this Self&& self) noexcept
    requires meta::no_duplicates<Ts...> && meta::OneOf<T, Ts...>
  {
    return memory::forward<Self>(self)
        .template get_option<meta::first_type_index<T, Ts...>>();
  }

  template <typename T> constexpr bool is_a(this Union const& self) noexcept {
    return self
        .visit_option(
            []<typename U>(U const& /*value*/) { return meta::SameAs<T, U>; })
        .value_or(false);
  }

  constexpr bool operator==(this Union const& self,
                            Union const&      other) noexcept {
    if (self._index != other._index) {
      return false;
    }
    return self.visit([&other]<typename T>(T const& value) {
      return other.get_unchecked<T>() == value;
    });
  }

private:
  alignas(math::max(alignof(Ts)...))
      StackArray<u8, math::max(sizeof(Ts)...)> _bytes;
  using IndexMemberType =
      meta::Conditional<sizeof...(Ts) <= meta::Limits<u8>::MAX, u8, usize>;
  IndexMemberType _index = meta::Limits<IndexMemberType>::MAX;
}; // namespace yacsl::containers

} // namespace containers

namespace fmt {
template <typename... Ts> class Formatter<containers::Union<Ts...>> {
public:
  constexpr char const* parse(this Formatter& self, char const* fmt) noexcept {
    auto parser = FormatStringParser(fmt);
    self._fill  = parser.check_fill();
    self._align = parser.check_align(FormatStringParser::Align::Left);
    self._width = parser.check_width();
    self._debug = parser.skip('?');
    return parser.end_parse();
  }

  void format(this Formatter const& self, containers::String* buf,
              containers::Union<Ts...> const& value) noexcept {
    self.format_impl(buf, value, meta::IndexSequenceToN<sizeof...(Ts)>{});
  }

private:
  char                      _fill  = '\0';
  FormatStringParser::Align _align = FormatStringParser::Align{255};
  bool                      _debug = false;
  u32                       _width = 0;

private:
  template <usize... I>
  void format_impl(this Formatter const& self, containers::String* buf,
                   containers::Union<Ts...> const& value,
                   meta::IndexSequence<I...> /*seq*/) {
    if (self._width == 0) {
      if (self._debug) {
        format_to(buf, "(variant {}) ", value.index());
      }
      (..., [&] {
        if (value.index() == I) {
          format_to(buf, "{}", value.template get_unchecked<I>());
        }
      }());
    } else {
      containers::String formatted;
      if (self._debug) {
        format_to(&formatted, "(variant {}) ", value.index());
      }
      (..., [&] {
        if (value.index() == I) {
          format_to(&formatted, "{}", value.template get_unchecked<I>());
        }
      }());
      pad_string(
          buf, formatted.view(),
          {.width = self._width, .fill = self._fill, .align = self._align});
    }
  }
};
} // namespace fmt

} // namespace yacsl
