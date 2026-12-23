#pragma once

#include "yacsl/compiler/attributes.hpp"
#include "yacsl/containers/stack_array.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/meta/concepts.hpp"
#include "yacsl/meta/qualifiers.hpp"
#include "yacsl/ranges/integer_range.hpp"
#include "yacsl/ranges/slice.hpp"
#include "yacsl/type_aliases.hpp"

namespace yacsl::containers {

// THIS DOES NOT KEEP TRACK OF WHICH ELEMENTS WHERE CREATED AND DESTROYED, YOU
// ARE RESPONSIBLE FOR THAT.

template <typename T, usize N, meta::Integral SizeT = usize>
class StackArrayStorage {
public:
  template <typename... Args>
  constexpr void construct_at(this StackArrayStorage& self, SizeT index,
                              Args&&... args) {
    memory::construct_at(self.data() + index, memory::forward<Args>(args)...);
  }

  constexpr void destruct_at(this StackArrayStorage& self, SizeT index) {
    self.data()[index].~T();
  }

  constexpr void construct_all(this StackArrayStorage& self) {
    for (usize i = 0; i < N; ++i) {
      memory::construct_at(self.data() + i);
    }
  }
  constexpr void construct_all(this StackArrayStorage& self, T const& value) {
    for (usize i = 0; i < N; ++i) {
      memory::construct_at(self.data() + i, value);
    }
  }

  constexpr void destruct_all() {
    for (usize i = 0; i < N; ++i) {
      data()[i].~T();
    }
  }

  template <typename Self>
  [[nodiscard]] constexpr auto*
  data(this Self&& self YACSL_LIFETIMEBOUND) noexcept {
    return reinterpret_cast<meta::CopyCV<Self, T>*>(
        memory::forward<Self>(self)._data.data());
  }

  [[nodiscard]] constexpr SizeT
  len(this StackArrayStorage const& /*self*/) noexcept {
    return static_cast<SizeT>(N);
  }

  template <typename Self>
  [[nodiscard]] constexpr auto&& operator[](this Self&& self,
                                            SizeT       index) noexcept {
    return memory::forward<Self>(self).data()[index];
  }

  template <typename Self>
  [[nodiscard]] constexpr auto
  slice(this Self&& self YACSL_LIFETIMEBOUND) noexcept
      -> ranges::Slice<meta::CopyCV<Self, T>, SizeT> {
    return {memory::forward<Self>(self).data(), static_cast<SizeT>(N)};
  }
  template <typename Self>
  [[nodiscard]] constexpr auto
  reversed_slice(this Self&& self YACSL_LIFETIMEBOUND) noexcept
      -> ranges::ReversedSlice<meta::CopyCV<Self, T>, SizeT> {
    return {memory::forward<Self>(self).data(), static_cast<SizeT>(N)};
  }
  template <typename Self>
  [[nodiscard]] constexpr auto
  bytes(this Self&& self YACSL_LIFETIMEBOUND) noexcept {
    return memory::forward<Self>(self).slice().bytes();
  }

  [[nodiscard]] constexpr ranges::IntegerRange<SizeT>
  indices(this StackArrayStorage const& /*self*/) noexcept {
    return {0, N};
  }

  template <typename Self>
  [[nodiscard]] constexpr auto
  begin(this Self&& self YACSL_LIFETIMEBOUND) noexcept {
    return memory::forward<Self>(self).data();
  }
  template <typename Self>
  [[nodiscard]] constexpr auto
  end(this Self&& self YACSL_LIFETIMEBOUND) noexcept {
    return memory::forward<Self>(self).data() + N;
  }

private:
  // permits T to be unqualified if N == 0
  template <usize M> struct Props {
    static constexpr u32   VALUE = M * sizeof(T);
    static constexpr usize ALIGN = alignof(T);
  };
  template <> struct Props<0> {
    static constexpr u32   VALUE = 0;
    static constexpr usize ALIGN = 1;
  };
  YACSL_NO_UNIQUE_ADDRESS alignas(Props<N>::ALIGN)
      StackArray<u8, Props<N>::VALUE> _data;
};

} // namespace yacsl::containers
