#pragma once

#include "yacsl/compiler/attributes.hpp"
#include "yacsl/compiler/pragmas.hpp"
#include <pthread.h>

namespace yacsl::threads {

class Mutex {
public:
  constexpr Mutex() noexcept = default;
  Mutex(Mutex const&)        = delete;
  Mutex(Mutex&&) noexcept    = delete;

  ~Mutex() noexcept = default;

  Mutex& operator=(Mutex const&)     = delete;
  Mutex& operator=(Mutex&&) noexcept = delete;

  void lock(this Mutex& self) noexcept { pthread_mutex_lock(&self._handle); }
  bool try_lock(this Mutex& self) noexcept {
    return static_cast<bool>(pthread_mutex_trylock(&self._handle));
  }
  void unlock(this Mutex& self) noexcept {
    pthread_mutex_unlock(&self._handle);
  }

private:
  YACSL_GCC_PRAGMA(GCC diagnostic push)
  YACSL_GCC_PRAGMA(GCC diagnostic ignored "-Wzero-as-null-pointer-constant")
  pthread_mutex_t _handle = PTHREAD_MUTEX_INITIALIZER;
  YACSL_GCC_PRAGMA(GCC diagnostic pop)
};

class MutexLock {
public:
  explicit MutexLock(YACSL_LIFETIMEBOUND Mutex& mutex) noexcept
      : _mutex(&mutex) {
    _mutex->lock();
  }
  MutexLock(MutexLock const&)     = delete;
  MutexLock(MutexLock&&) noexcept = delete;

  ~MutexLock() noexcept { _mutex->unlock(); }

  MutexLock& operator=(MutexLock const&)     = delete;
  MutexLock& operator=(MutexLock&&) noexcept = delete;

private:
  Mutex* _mutex;
};

} // namespace yacsl::threads
