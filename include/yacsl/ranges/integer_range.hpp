#pragma once

#include "yacsl/meta/concepts.hpp"

namespace yacsl::ranges {

template <meta::Integral T, bool Reversed = false> class IntegerRange;

template <meta::Integral T> using ReversedIntegerRange = IntegerRange<T, true>;

template <meta::Integral T, bool Reversed> class IntegerRange {
public:
  class Iterator {
  public:
    explicit constexpr Iterator(T value) noexcept : _value(value) {}

    [[nodiscard]] constexpr T operator*(this Iterator self) noexcept {
      return self._value;
    }

    constexpr Iterator& operator++(this Iterator& self) noexcept {
      self._value += Reversed ? static_cast<T>(-1) : static_cast<T>(1);
      return self;
    }
    constexpr Iterator& operator--(this Iterator& self) noexcept {
      self._value += Reversed ? static_cast<T>(1) : static_cast<T>(-1);
      return self;
    }
    constexpr Iterator operator++(this Iterator& self, int) noexcept {
      auto ret = self;
      ++self;
      return ret;
    }
    constexpr Iterator operator--(this Iterator& self, int) noexcept {
      auto ret = self;
      --self;
      return ret;
    }

    [[nodiscard]] constexpr bool operator<=>(this Iterator self,
                                             Iterator other) noexcept = default;

    [[nodiscard]] constexpr operator T(this Iterator self) noexcept {
      return self._value;
    }
    [[nodiscard]] constexpr T operator-(this Iterator self,
                                        Iterator      other) noexcept {
      return self._value - other._value;
    }

  private:
    T _value;
  };

  constexpr IntegerRange() noexcept = default;
  constexpr IntegerRange(T begin, T end) noexcept : _begin(begin), _end(end) {}

  [[nodiscard]] constexpr auto begin(this IntegerRange self) noexcept {
    return Iterator(self._begin);
  }
  [[nodiscard]] constexpr auto end(this IntegerRange self) noexcept {
    return Iterator(self._end);
  }

  [[nodiscard]] constexpr T len(this IntegerRange self) noexcept {
    return Reversed ? self._begin - self._end : self._end - self._begin;
  }

  [[nodiscard]] constexpr IntegerRange<T, true>
  range(this IntegerRange self) noexcept {
    if constexpr (Reversed) {
      return IntegerRange<T, false>{self._end + 1, self._begin + 1};
    }
    return self;
  }
  [[nodiscard]] constexpr IntegerRange<T, true>
  reversed_range(this IntegerRange self) noexcept {
    if constexpr (Reversed) {
      return self;
    }
    return IntegerRange<T, true>{self._end - 1, self._begin - 1};
  }

private:
  T _begin = 0;
  T _end   = 0;
};

} // namespace yacsl::ranges
