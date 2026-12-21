#include "yacsl/memory/arena.hpp"

#include <stdlib.h>

#include "yacsl/debug/assert.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/type_aliases.hpp"

#if __has_feature(leak_sanitizer) || __has_feature(address_sanitizer)
#include <sanitizer/lsan_interface.h>
#endif

// NOLINTBEGIN(performance-no-int-to-ptr)

namespace yacsl::memory {

namespace {
struct Metadata {
  alignas(16) uptr last_begin;
  uptr last_end;
};
} // namespace

void Arena::reserve(this Arena& self, usize capacity) noexcept {
  if (self._begin == 0 && capacity < self._initial_capacity) {
    capacity = self._initial_capacity;
  }

  Metadata metadata = {
      .last_begin = self._begin,
      .last_end   = self._end,
  };
  self._begin = reinterpret_cast<uptr>(malloc(capacity + sizeof(Metadata)));
  self._end   = self._begin + capacity;
  self._ptr   = self._begin + sizeof(Metadata);

#if __has_feature(leak_sanitizer) || __has_feature(address_sanitizer)
  __lsan_ignore_object(reinterpret_cast<void*>(self._begin));
#endif

  debug::assert_(self._begin != 0, "[Arena] malloc failed.");
  construct_at(reinterpret_cast<Metadata*>(self._begin), metadata);
}

void Arena::free_all(this Arena& self) noexcept {
  while (self._begin != 0) {
    Metadata metadata = *reinterpret_cast<Metadata*>(self._begin);
    ::free(reinterpret_cast<void*>(self._begin));
    self._begin = metadata.last_begin;
  }
  self._begin = self._end = self._ptr = 0;
}

Arena::Scope::~Scope() noexcept {
  while (_ptr < _arena._begin || _ptr > _arena._end) {
    Metadata metadata = *reinterpret_cast<Metadata*>(_arena._begin);
    ::free(reinterpret_cast<void*>(_arena._begin));
    _arena._begin = metadata.last_begin;
    _arena._end   = metadata.last_end;
    _arena._ptr   = _arena._begin + sizeof(Metadata);
  }
  _arena._ptr = _ptr;
}

} // namespace yacsl::memory

// NOLINTEND(performance-no-int-to-ptr)
