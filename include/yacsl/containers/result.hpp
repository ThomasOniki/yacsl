#pragma once

#include "yacsl/compiler/attributes.hpp"
#include "yacsl/containers/option.hpp"
#include "yacsl/debug/panic.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/meta/conditional.hpp"
#include "yacsl/meta/qualifiers.hpp"
#include "yacsl/meta/type_string.hpp"
#include "yacsl/utils/nil.hpp"

namespace yacsl::containers {

template <typename T, typename E> class Result {
private:
  struct ValueTag {};
  struct ErrorTag {};

  template <typename... Args>
  Result(ValueTag /*tag*/, Args&&... args)
    requires(!meta::ReferenceType<T>)
      : _value(memory::forward<Args>(args)...) {}

  Result(ValueTag /*tag*/, T ref)
    requires meta::ReferenceType<T>
      : _value(&ref) {}

  template <typename... Args>
  Result(ErrorTag /*tag*/, Args&&... args)
    requires(!meta::ReferenceType<E>)
      : _error(memory::forward<Args>(args)...), _is_error(true) {}

  Result(ErrorTag /*tag*/, E ref)
    requires meta::ReferenceType<E>
      : _error(&ref), _is_error(true) {}

public:
  template <meta::MaybeCVRef<E> Err>
  Result(Err&& err) : _error(memory::forward<Err>(err)), _is_error(true) {}
  Result(T const& value)
    requires(!meta::ReferenceType<T>)
      : _value(value) {}
  Result(T&& value) : _value(memory::move(value)) {}

  template <typename... Args> static Result new_error(Args&&... args) {
    return Result(ErrorTag{}, memory::forward<Args>(args)...);
  }
  template <typename... Args> static Result new_value(Args&&... args) {
    return Result(ValueTag{}, memory::forward<Args>(args)...);
  }

  ~Result() noexcept { destroy(); }

  constexpr Result(Result const& other) noexcept : _is_error(other._is_error) {
    if (other._is_error) [[unlikely]] {
      memory::construct_at(&_error, other._error);
    } else {
      memory::construct_at(&_value, other._value);
    }
  }
  constexpr Result(Result&& other) noexcept : _is_error(other._is_error) {
    if (other._is_error) [[unlikely]] {
      memory::construct_at(&_error, memory::move(other._error));
    } else {
      memory::construct_at(&_value, memory::move(other._value));
    }
  }

  constexpr Result& operator=(this Result& self YACSL_LIFETIMEBOUND,
                              Result const&     other) noexcept {
    if (&other == &self) [[unlikely]] {
      return self;
    }
    self.destroy();
    self._is_error = other._is_error;
    if (other._is_error) [[unlikely]] {
      memory::construct_at(&self._error, other._error);
    } else {
      memory::construct_at(&self._value, other._value);
    }
    return self;
  }

  constexpr Result& operator=(this Result& self YACSL_LIFETIMEBOUND,
                              Result&&          other) noexcept {
    self.destroy();
    self._is_error = other._is_error;
    if (other._is_error) [[unlikely]] {
      memory::construct_at(&self._error, memory::move(other._error));
    } else {
      memory::construct_at(&self._value, memory::move(other._value));
    }
    return self;
  }

  [[nodiscard]] constexpr bool is_value(this Result const& self) noexcept {
    return !self._is_error;
  }
  [[nodiscard]] constexpr bool is_error(this Result const& self) noexcept {
    return self._is_error;
  }

  template <typename Self>
  auto value_option(this Self&& self YACSL_LIFETIMEBOUND) noexcept
      -> Option<decltype((memory::forward<Self>(self)._value))>
    requires(!meta::ReferenceType<T>)
  {
    if (self._is_error) {
      return utils::NIL;
    }
    return memory::forward<Self>(self)._value;
  }
  template <typename Self>
  [[nodiscard]] constexpr auto&&
  value(this Self&& self YACSL_LIFETIMEBOUND) noexcept
    requires(!meta::ReferenceType<T>)
  {
    if (self._is_error) [[unlikely]] {
      debug::panic("Result<{}, {}> is error {}.", meta::TYPE_STRING<T>,
                   meta::TYPE_STRING<E>, self.get_error());
    }
    return memory::forward<Self>(self)._value;
  }
  template <typename Self>
  [[nodiscard]] constexpr auto&&
  value_unchecked(this Self&& self YACSL_LIFETIMEBOUND) noexcept
    requires(!meta::ReferenceType<T>)
  {
    if (self._is_error) [[unlikely]] {
      debug::unreachable("Result<{}, {}> is error {}.", meta::TYPE_STRING<T>,
                         meta::TYPE_STRING<E>, self.get_error());
    }
    return memory::forward<Self>(self)._value;
  }

  template <typename Self>
  auto value_option(this Self&& self) noexcept -> Option<T>
    requires meta::ReferenceType<T>
  {
    if (self._is_error) {
      return utils::NIL;
    }
    return memory::forward<T>(*memory::forward<Self>(self)._value);
  }
  template <typename Self>
  [[nodiscard]] constexpr auto&& value(this Self&& self) noexcept
    requires meta::ReferenceType<T>
  {
    if (self._is_error) [[unlikely]] {
      debug::panic("Result<{}, {}> is error {}.", meta::TYPE_STRING<T>,
                   meta::TYPE_STRING<E>, self.get_error());
    }
    return memory::forward<T>(*memory::forward<Self>(self)._value);
  }
  template <typename Self>
  [[nodiscard]] constexpr auto&& value_unchecked(this Self&& self) noexcept
    requires meta::ReferenceType<T>
  {
    if (self._is_error) [[unlikely]] {
      debug::unreachable("Result<{}, {}> is error {}.", meta::TYPE_STRING<T>,
                         meta::TYPE_STRING<E>, self.get_error());
    }
    return memory::forward<T>(*memory::forward<Self>(self)._value);
  }

  template <typename Self>
  auto error_option(this Self&& self) noexcept
      -> Option<decltype((memory::forward<Self>(self)._error))>
    requires(!meta::ReferenceType<E>)
  {
    if (self._is_error) {
      return utils::NIL;
    }
    return memory::forward<Self>(self)._error;
  }
  template <typename Self>
  [[nodiscard]] constexpr auto&& error(this Self&& self) noexcept
    requires(!meta::ReferenceType<E>)
  {
    if (!self._is_error) [[unlikely]] {
      debug::panic("Result<{}, {}> is value {}.", meta::TYPE_STRING<T>,
                   meta::TYPE_STRING<E>, self.get_value());
    }
    return memory::forward<Self>(self)._error;
  }
  template <typename Self>
  [[nodiscard]] constexpr auto&& error_unchecked(this Self&& self) noexcept
    requires(!meta::ReferenceType<E>)
  {
    if (!self._is_error) [[unlikely]] {
      debug::unreachable("Result<{}, {}> is value {}.", meta::TYPE_STRING<T>,
                         meta::TYPE_STRING<E>, self.get_value());
    }
    return memory::forward<Self>(self)._error;
  }

  template <typename Self>
  auto error_option(this Self&& self) noexcept -> Option<E>
    requires meta::ReferenceType<E>
  {
    if (self._is_error) {
      return utils::NIL;
    }
    return memory::forward<Self>(self)._error;
  }
  template <typename Self>
  [[nodiscard]] constexpr auto&& error(this Self&& self) noexcept
    requires meta::ReferenceType<E>
  {
    if (!self._is_error) [[unlikely]] {
      debug::panic("Result<{}, {}> is value {}.", meta::TYPE_STRING<T>,
                   meta::TYPE_STRING<E>, self.get_value());
    }
    return memory::forward<E>(*memory::forward<Self>(self)._error);
  }
  template <typename Self>
  [[nodiscard]] constexpr auto&& error_unchecked(this Self&& self) noexcept
    requires meta::ReferenceType<E>
  {
    if (!self._is_error) [[unlikely]] {
      debug::unreachable("Result<{}, {}> is value {}.", meta::TYPE_STRING<T>,
                         meta::TYPE_STRING<E>, self.get_value());
    }
    return memory::forward<E>(*memory::forward<Self>(self)._error);
  }

  template <typename Self, typename F>
  auto transform(this Self&& self, F&& func)
      -> Result<decltype(func(self.value())), E> {
    if (self._is_error) [[unlikely]] {
      return memory::forward<E>(memory::forward<Self>(self).get_error());
    }
    return memory::forward<F>(func)(memory::forward<Self>(self).get_value());
  }

  [[nodiscard]] constexpr bool operator==(this Result const& self,
                                          Result const&      other) noexcept {
    if (self._is_error != other._is_error) {
      return false;
    }
    if (!self._is_error) {
      return self._value == other._value;
    }
    return self._error == other._error;
  }

private:
  template <typename Self> void destroy(this Self&& self) noexcept {
    if (self._is_error) [[unlikely]] {
      memory::forward<Self>(self)._error.~ErrorVarient();
    } else {
      memory::forward<Self>(self)._value.~ValueVarient();
    }
  }

  template <typename Self> auto&& get_value(this Self&& self) noexcept {
    if constexpr (meta::ReferenceType<T>) {
      return memory::forward<T>(*memory::forward<Self>(self)._value);
    } else {
      return memory::forward<Self>(self)._value;
    }
  }

  template <typename Self> auto&& get_error(this Self&& self) noexcept {
    if constexpr (meta::ReferenceType<E>) {
      return memory::forward<E>(*memory::forward<Self>(self)._error);
    } else {
      return memory::forward<Self>(self)._error;
    }
  }

private:
  using ValueVarient =
      meta::Conditional<meta::ReferenceType<T>, meta::RemoveReference<T>*, T>;
  using ErrorVarient =
      meta::Conditional<meta::ReferenceType<E>, meta::RemoveReference<E>*, E>;
  union {
    ValueVarient _value;
    ErrorVarient _error;
  };
  bool _is_error = false;
};

} // namespace yacsl::containers
