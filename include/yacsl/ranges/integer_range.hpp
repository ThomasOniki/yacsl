#pragma once

#include "yacsl/meta/concepts.hpp"

namespace yacsl::ranges {

template <meta::Integral T, bool Reversed = false> class IntegerRange;

template <meta::Integral T> using ReversedIntegerRange = IntegerRange<T, true>;

template <meta::Integral T, bool Reversed> class IntegerRange {
public:
  class Iterator {
  public:
    explicit constexpr Iterator(T value) noexcept : value_(value) {}

    [[nodiscard]] constexpr T operator*(this Iterator self) noexcept {
      return self.value_;
    }

    constexpr Iterator& operator++(this Iterator& self) noexcept {
      self.value_ += Reversed ? static_cast<T>(-1) : static_cast<T>(1);
      return self;
    }
    constexpr Iterator& operator--(this Iterator& self) noexcept {
      self.value_ += Reversed ? static_cast<T>(1) : static_cast<T>(-1);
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
      return self.value_;
    }
    [[nodiscard]] constexpr T operator-(this Iterator self,
                                        Iterator      other) noexcept {
      return self.value_ - other.value_;
    }

  private:
    T value_;
  };

  constexpr IntegerRange() noexcept = default;
  constexpr IntegerRange(T begin, T end) noexcept : begin_(begin), end_(end) {}

  [[nodiscard]] constexpr auto begin(this IntegerRange self) noexcept {
    return Iterator(self.begin_);
  }
  [[nodiscard]] constexpr auto end(this IntegerRange self) noexcept {
    return Iterator(self.end_);
  }

  [[nodiscard]] constexpr T len(this IntegerRange self) noexcept {
    return Reversed ? self.begin_ - self.end_ : self.end_ - self.begin_;
  }

  [[nodiscard]] constexpr IntegerRange<T, true>
  range(this IntegerRange self) noexcept {
    if constexpr (Reversed) {
      return IntegerRange<T, false>{self.end_ + 1, self.begin_ + 1};
    }
    return self;
  }
  [[nodiscard]] constexpr IntegerRange<T, true>
  reversed_range(this IntegerRange self) noexcept {
    if constexpr (Reversed) {
      return self;
    }
    return IntegerRange<T, true>{self.end_ - 1, self.begin_ - 1};
  }

private:
  T begin_ = 0;
  T end_   = 0;
};

} // namespace yacsl::ranges
