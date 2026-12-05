#pragma once

#include <math.h>

namespace yacsl::math {

template <typename T> constexpr T sin(T value) noexcept;
template <typename T> constexpr T cos(T value) noexcept;

template <> constexpr float sin(float value) noexcept { return ::sinf(value); }
template <> constexpr float cos(float value) noexcept { return ::cosf(value); }

template <> constexpr double sin(double value) noexcept { return ::sin(value); }
template <> constexpr double cos(double value) noexcept { return ::cos(value); }

} // namespace yacsl::math
