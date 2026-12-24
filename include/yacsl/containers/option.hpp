#pragma once

#include "yacsl/containers/stack_storage.hpp"
#include "yacsl/debug/assert.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/meta/qualifiers.hpp"
#include "yacsl/meta/type_string.hpp"
#include "yacsl/utils/nil.hpp"

namespace yacsl::containers {

template <typename T> class Option {
public:
  constexpr Option(utils::Nil /*nil*/) noexcept : _is_value(false) {}

  template <typename... Args>
  constexpr Option(Args&&... args) noexcept : _is_value(true) {
    _value.construct(memory::forward<Args>(args)...);
  }

  constexpr ~Option() noexcept {
    if (_is_value) {
      _value.destruct();
    }
  }

  constexpr Option(Option const& other) noexcept : _is_value(other._is_value) {
    if (_is_value) {
      _value.construct(*other._value);
    }
  }
  constexpr Option(Option&& other) noexcept : _is_value(other._is_value) {
    if (_is_value) {
      _value.construct(memory::move(*other._value));
    }
  }

  constexpr Option& operator=(this Option& self YACSL_LIFETIMEBOUND,
                              Option const&     other) noexcept {
    if (&other == &self) [[unlikely]] {
      return self;
    }
    if (self._is_value) {
      self._value.destruct();
    }
    self._is_value = other._is_value;
    if (self._is_value) {
      self._value.construct(*other._value);
    }
    return self;
  }
  constexpr Option& operator=(this Option& self YACSL_LIFETIMEBOUND,
                              Option&&          other) noexcept {
    if (self._is_value) {
      self._value.destruct();
    }
    self._is_value = other._is_value;
    if (self._is_value) {
      self._value.construct(memory::move(*other._value));
    }
    return self;
  }

  constexpr Option& operator=(this Option& self YACSL_LIFETIMEBOUND,
                              utils::Nil /*nil*/) noexcept {
    if (self._is_value) {
      self._value.destruct();
      self._is_value = false;
    }
    return self;
  }
  constexpr Option& operator=(this Option& self YACSL_LIFETIMEBOUND,
                              T const&          value) noexcept {
    if (self._is_value) {
      self._value.destruct();
    }
    self._is_value = true;
    self._value.construct(value);
    return self;
  }
  constexpr Option& operator=(this Option& self YACSL_LIFETIMEBOUND,
                              T&&               value) noexcept {
    if (self._is_value) {
      self._value.destruct();
    }
    self._is_value = true;
    self._value.construct(memory::move(value));
    return self;
  }

  template <typename Self, typename... Args>
  constexpr auto&& emplace(this Self&& self YACSL_LIFETIMEBOUND,
                           Args&&... args) {
    if (self._is_value) {
      self._value.destruct();
    }
    self._is_value = true;
    return memory::forward<Self>(self)._value.construct(
        memory::forward<Args>(args)...);
  }

  [[nodiscard]] constexpr bool operator==(this Option const& self,
                                          utils::Nil /*nil*/) noexcept {
    return !self._is_value;
  }
  [[nodiscard]] constexpr bool operator==(this Option const& self,
                                          T const&           value) noexcept {
    return self._is_value && *self._value == value;
  }

  [[nodiscard]] constexpr bool is_nil(this Option const& self) noexcept {
    return !self._is_value;
  }
  [[nodiscard]] constexpr bool is_value(this Option const& self) noexcept {
    return self._is_value;
  }

  template <typename Self>
  [[nodiscard]] constexpr auto&& value(this Self&& self) noexcept {
    yacsl::debug::assert_(self._is_value, "Option<{}> is nil.",
                          meta::TYPE_STRING<T>);
    return *memory::forward<Self>(self)._value;
  }
  template <typename Self>
  [[nodiscard]] constexpr auto&& value_unchecked(this Self&& self) noexcept {
    yacsl::debug::assert_unchecked(self._is_value, "Option<{}> is nil.",
                                   meta::TYPE_STRING<T>);
    return *memory::forward<Self>(self)._value;
  }

  template <typename Self, typename... Args>
  [[nodiscard]] constexpr T value_or(this Self&& self,
                                     Args&&... args) noexcept {
    if (self._is_value) {
      return *memory::forward<Self>(self)._value;
    }
    return T(memory::forward<Args>(args)...);
  }

  template <typename Self, typename F>
  auto transform(this Self&& self, F&& func)
      -> Option<decltype(func(*self._value))> {
    if (self._is_value) {
      return memory::forward<F>(func)(*memory::forward<Self>(self)._value);
    }
    return utils::NIL;
  }

private:
  StackStorage<T> _value;
  bool            _is_value;
};

template <meta::ReferenceType T> class Option<T> {
public:
  constexpr Option(utils::Nil /*nil*/) noexcept {}

  constexpr Option(T value) noexcept : _ptr(&value) {}

  constexpr ~Option() noexcept                                      = default;
  constexpr Option(Option const&) noexcept                          = default;
  constexpr Option(Option&&) noexcept                               = default;
  constexpr Option& operator=(this Option&, Option const&) noexcept = default;
  constexpr Option& operator=(this Option&, Option&&) noexcept      = default;

  constexpr Option& operator=(this Option& self YACSL_LIFETIMEBOUND,
                              utils::Nil /*nil*/) noexcept {
    self._ptr = nullptr;
    return self;
  }
  constexpr Option& operator=(this Option& self YACSL_LIFETIMEBOUND,
                              T                 value) noexcept {
    self._ptr = &value;
    return self;
  }

  constexpr T emplace(this Option& self YACSL_LIFETIMEBOUND, T value) {
    self._ptr = &value;
    return memory::forward<T>(*self._ptr);
  }

  [[nodiscard]] constexpr bool is_nil(this Option const& self) noexcept {
    return self._ptr == nullptr;
  }
  [[nodiscard]] constexpr bool is_value(this Option const& self) noexcept {
    return self._ptr != nullptr;
  }

  [[nodiscard]] constexpr bool operator==(this Option const& self,
                                          utils::Nil /*nil*/) noexcept {
    return self._ptr == nullptr;
  }
  [[nodiscard]] constexpr bool operator==(
      this Option const&                                     self,
      meta::CopyReference<T, meta::RemoveReference<T> const> value) noexcept {
    return self._ptr != nullptr && *self._ptr == value;
  }

  template <typename Self>
  [[nodiscard]] constexpr auto&& value(this Self&& self) noexcept {
    yacsl::debug::assert_(self._ptr != nullptr, "Option<{}> is nil.",
                          meta::TYPE_STRING<T>);
    return memory::forward<meta::CopyCV<Self, T>>(
        *memory::forward<Self>(self)._ptr);
  }
  template <typename Self>
  [[nodiscard]] constexpr auto&& value_unchecked(this Self&& self) noexcept {
    yacsl::debug::assert_unchecked(self._ptr != nullptr, "Option<{}> is nil.",
                                   meta::TYPE_STRING<T>);
    return memory::forward<meta::CopyCV<Self, T>>(
        *memory::forward<Self>(self)._ptr);
  }

  template <typename Self, typename F>
  auto transform(this Self&& self, F&& func)
      -> Option<decltype(func(*self._ptr))> {
    if (self._ptr != nullptr) {
      return memory::forward<F>(func)(*memory::forward<Self>(self)._ptr);
    }
    return utils::NIL;
  }

private:
  meta::RemoveReference<T>* _ptr = nullptr;
};

} // namespace yacsl::containers
