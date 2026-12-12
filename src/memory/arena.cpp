#include "yacsl/memory/arena.hpp"
#include "yacsl/debug/assert.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/type_aliases.hpp"
#include <stdlib.h>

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
  if (self.begin_ == 0 && capacity < self.initial_capacity_) {
    capacity = self.initial_capacity_;
  }

  Metadata metadata = {
      .last_begin = self.begin_,
      .last_end   = self.end_,
  };
  self.begin_ = reinterpret_cast<uptr>(malloc(capacity + sizeof(Metadata)));
  self.end_   = self.begin_ + capacity;
  self.ptr_   = self.begin_ + sizeof(Metadata);

#if __has_feature(leak_sanitizer) || __has_feature(address_sanitizer)
  __lsan_ignore_object(reinterpret_cast<void*>(self.begin_));
#endif

  debug::assert_(self.begin_ != 0, "[Arena] malloc failed.");
  construct_at(reinterpret_cast<Metadata*>(self.begin_), metadata);
}

void Arena::free_all(this Arena& self) noexcept {
  while (self.begin_ != 0) {
    Metadata metadata = *reinterpret_cast<Metadata*>(self.begin_);
    ::free(reinterpret_cast<void*>(self.begin_));
    self.begin_ = metadata.last_begin;
  }
  self.begin_ = self.end_ = self.ptr_ = 0;
}

Arena::Scope::~Scope() noexcept {
  while (ptr_ < arena_.begin_ || ptr_ > arena_.end_) {
    Metadata metadata = *reinterpret_cast<Metadata*>(arena_.begin_);
    ::free(reinterpret_cast<void*>(arena_.begin_));
    arena_.begin_ = metadata.last_begin;
    arena_.end_   = metadata.last_end;
    arena_.ptr_   = arena_.begin_ + sizeof(Metadata);
  }
  arena_.ptr_ = ptr_;
}

} // namespace yacsl::memory

// NOLINTEND(performance-no-int-to-ptr)
