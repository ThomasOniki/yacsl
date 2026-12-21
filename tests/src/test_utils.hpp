#pragma once

#include "yacsl/compiler/attributes.hpp"
#include "yacsl/compiler/pragmas.hpp"
#include "yacsl/containers/stack_array.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/memory/raw_memory.hpp"
#include "yacsl/memory/singleton_allocator.hpp"
#include "yacsl/testing/run.hpp"
#include "yacsl/type_aliases.hpp"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <malloc.h>
#else
#include <stdlib.h>
#endif

YACSL_GCC_OR_CLANG_PRAGMA(GCC diagnostic ignored "-Wformat-zero-length")

#define FAIL(...)                                                              \
  do {                                                                         \
    yacsl::testing::fail_quietly();                                            \
    fprintf(stderr, "Failed test at %s:%d\n", __FILE__, __LINE__);             \
    fprintf(stderr, "" __VA_ARGS__);                                           \
  } while (false)

#define EXPECT(cond, ...)                                                      \
  do {                                                                         \
    bool _result = cond;                                                       \
    if (!_result) [[unlikely]] {                                               \
      yacsl::testing::fail_quietly();                                          \
      fprintf(stderr, "EXPECT(%s) failed at %s:%d\n", #cond, __FILE__,         \
              __LINE__);                                                       \
      fprintf(stderr, "" __VA_ARGS__);                                         \
    }                                                                          \
  } while (false)

#define EXPECT_STREQ(lhs, rhs, ...)                                            \
  do {                                                                         \
    bool _eq = (lhs) != nullptr && (rhs) != nullptr;                           \
    _eq      = _eq && strcmp(lhs, rhs) == 0;                                   \
    _eq      = _eq || ((lhs) == nullptr && (rhs) == nullptr);                  \
    _eq      = _eq || ((lhs) == nullptr && (rhs)[0] == '\0');                  \
    _eq      = _eq || ((rhs) == nullptr && (lhs)[0] == '\0');                  \
    if (!_eq) [[unlikely]] {                                                   \
      yacsl::testing::fail_quietly();                                          \
      fprintf(stderr,                                                          \
              "EXPECT_STREQ(%s, %s) failed at %s:%d\nlhs: '%s'\nrhs: '%s'\n",  \
              #lhs, #rhs, __FILE__, __LINE__,                                  \
              (lhs) == nullptr ? "(nullptr)" : (lhs),                          \
              (rhs) == nullptr ? "(nullptr)" : (rhs));                         \
      fprintf(stderr, "" __VA_ARGS__);                                         \
    }                                                                          \
  } while (false)

template <typename T> struct DynamicArray {
  constexpr DynamicArray() noexcept = default;
  constexpr ~DynamicArray() noexcept { delete[] ptr; }

  DynamicArray(DynamicArray&&)                 = delete;
  DynamicArray(DynamicArray const&)            = delete;
  DynamicArray& operator=(DynamicArray&&)      = delete;
  DynamicArray& operator=(DynamicArray const&) = delete;

  constexpr void push(this DynamicArray& self, T value) {
    T* mem = new T[self.len + 1];
    for (size_t i = 0; i < self.len; ++i) {
      mem[i] = self.ptr[i];
    }
    delete[] self.ptr;
    self.ptr             = mem;
    self.ptr[self.len++] = value;
  }

  constexpr void clear(this DynamicArray& self) {
    delete[] self.ptr;
    self.ptr = nullptr;
    self.len = 0;
  }

  T*     ptr = nullptr;
  size_t len = 0;
};

struct DynamicCString {
  constexpr DynamicCString(char const* cstr) : len(strlen(cstr)) {
    ptr = new char[len + 1];
    memcpy(ptr, cstr, len + 1);
  }

  constexpr DynamicCString() noexcept = default;
  constexpr ~DynamicCString() noexcept { delete[] ptr; }

  DynamicCString(DynamicCString&&)                 = delete;
  DynamicCString(DynamicCString const&)            = delete;
  DynamicCString& operator=(DynamicCString&&)      = delete;
  DynamicCString& operator=(DynamicCString const&) = delete;

  constexpr void clear(this DynamicCString& self) noexcept {
    delete[] self.ptr;
    self.ptr = nullptr;
    self.len = 0;
  }

  YACSL_GCC_OR_CLANG_ATTR([[gnu::format(printf, 2, 3)]])
  // NOLINTNEXTLINE(modernize-avoid-variadic-functions)
  void printf_to(this DynamicCString& self, char const* fmt, ...) {
    yacsl::containers::StackArray<char, 256> buf = {};
    va_list                                  vargs{};
    va_start(vargs, fmt);
    auto len =
        static_cast<size_t>(vsnprintf(buf.data(), buf.len(), fmt, vargs));
    va_end(vargs);

    char* mem = new char[self.len + len + 1];
    memcpy(mem, self.ptr, self.len);
    memcpy(mem + self.len, buf.data(), len);

    delete[] self.ptr;

    self.ptr = mem;
    self.len += len;
    self.ptr[self.len] = '\0';
  }

  constexpr bool operator==(this DynamicCString const& self,
                            DynamicCString const&      other) {
    return self.len == other.len && memcmp(self.ptr, other.ptr, self.len) == 0;
  }

  char*  ptr = nullptr;
  size_t len = 0;
};

class SMFTracker {
public:
  SMFTracker() : _name("default") {
    LOGS.printf_to("default constructed 'default'\n");
  }

  explicit SMFTracker(char const* name) : _name(name) {
    LOGS.printf_to("constructed '%s'\n", name);
  }
  SMFTracker(SMFTracker const& other) {
    _name.printf_to("%s (copy)", other._name.ptr);
    LOGS.printf_to("copy constructed '%s'\n", other._name.ptr);
  }
  SMFTracker(SMFTracker&& other) noexcept {
    _name.printf_to("%s (moved)", other._name.ptr);
    LOGS.printf_to("move constructed '%s'\n", other._name.ptr);
  }
  ~SMFTracker() noexcept { LOGS.printf_to("destroyed '%s'\n", _name.ptr); }
  SMFTracker& operator=(this SMFTracker& self, SMFTracker const& other) {
    if (&other == &self) {
      return self;
    }
    self._name.clear();
    self._name.printf_to("%s (copy assigned)", other._name.ptr);
    LOGS.printf_to("copy assigned '%s'\n", other._name.ptr);
    return self;
  }
  [[maybe_unused]] SMFTracker& operator=(this SMFTracker& self,
                                         SMFTracker&&     other) noexcept {
    self._name.clear();
    self._name.printf_to("%s (move assigned)", other._name.ptr);
    LOGS.printf_to("move assigned '%s'\n", other._name.ptr);
    return self;
  }

  constexpr bool operator==(this SMFTracker const&,
                            SMFTracker const&) noexcept = default;

public:
  inline static DynamicCString LOGS;
  DynamicCString               _name;
};

struct TestAllocator {
  using SizeT = size_t;

  inline static constinit thread_local bool ALWAYS_RETURN_EQUAL = false;

  [[nodiscard]] constexpr bool operator==(this TestAllocator const& self,
                                          TestAllocator const&      other) {
    return ALWAYS_RETURN_EQUAL || &self == &other;
  }

  yacsl::memory::RawMemory<SizeT>
  allocate(this TestAllocator& /*self*/,
           yacsl::memory::RawMemory<SizeT>::Layout layout) noexcept {
#ifdef _WIN32
    void* ret = _aligned_malloc(static_cast<size_t>(layout.align), layout.size);
#else
    void* ret = aligned_alloc(layout.align, layout.size);
#endif
    dynarray_remove(freed, ret);
    dynarray_insert(allocated, ret);
    LOGS.printf_to("allocated %zu bytes\n", layout.size);
    PTR_LOGS.push(ret);
    return {
        .data   = static_cast<yacsl::u8*>(ret),
        .layout = layout,
    };
  }

  void deallocate(this TestAllocator& /*self*/,
                  yacsl::memory::RawMemory<SizeT> mem) noexcept {
    PTR_LOGS.push(mem.data);
    if (mem.data != nullptr) {
      EXPECT(!dynarray_has(freed, mem.data), "double free\n");
      EXPECT(dynarray_has(allocated, mem.data),
             "Tried to free unallocated pointer.\n");
      dynarray_insert(freed, mem.data);

#ifdef _WIN32
      _aligned_free(mem.data);
#else
      free(mem.data);
#endif
    }
    LOGS.printf_to("deallocated %zu bytes\n", mem.layout.size);
  }

  yacsl::memory::RawMemory<SizeT>
  reallocate_nocopy(this TestAllocator&             self,
                    yacsl::memory::RawMemory<SizeT> mem,
                    yacsl::usize                    new_size) {
    return self.allocate({.size = new_size, .align = mem.layout.align});
  }

  static constexpr bool dynarray_has(DynamicArray<void*> const& arr,
                                     void*                      ptr) {
    for (size_t i = 0; i < arr.len; ++i) {
      if (arr.ptr[i] == ptr) {
        return true;
      }
    }
    return false;
  }
  static constexpr void dynarray_insert(DynamicArray<void*>& arr,
                                        void*                to_insert) {
    for (size_t i = 0; i < arr.len; ++i) {
      if (arr.ptr[i] == nullptr) {
        arr.ptr[i] = to_insert;
        return;
      }
    }
    arr.push(to_insert);
  }
  static constexpr bool dynarray_remove(DynamicArray<void*>& arr,
                                        void*                to_remove) {
    for (size_t i = 0; i < arr.len; ++i) {
      if (arr.ptr[i] == to_remove) {
        arr.ptr[i] = nullptr;
        return true;
      }
    }
    return false;
  }

  inline static DynamicArray<void*> freed;
  inline static DynamicArray<void*> allocated;

  inline static DynamicArray<void*> PTR_LOGS;
  inline static DynamicCString      LOGS;

  SMFTracker _smf_tracker = SMFTracker("allocator");
};

using TestAllocatorSingleton =
    yacsl::memory::SingletonAllocator<TestAllocator, "main", true>;

constexpr void clear_logs() noexcept {
  SMFTracker::LOGS.clear();
  TestAllocator::LOGS.clear();
  TestAllocator::PTR_LOGS.clear();
}

constexpr void check_logs(char const* smf_logs, char const* alloc_logs = "") {
  EXPECT_STREQ(SMFTracker::LOGS.ptr, smf_logs);
  EXPECT_STREQ(TestAllocator::LOGS.ptr, alloc_logs);
  clear_logs();
}

template <typename F, typename... Args>
void run_test(char const* name, F&& func, Args&&... args) noexcept {
  printf("Test '%s' started...\n", name);
  clear_logs();
  if (yacsl::testing::run_quitely(yacsl::memory::forward<F>(func),
                                  yacsl::memory::forward<Args>(args)...)) {
    printf("Test '%s' succeeded!\n", name);
  } else {
    fprintf(stderr, "Test '%s' failed!\n", name);
  }
}
