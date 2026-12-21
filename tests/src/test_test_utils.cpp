#include <stdlib.h>

#include "test_utils.hpp"
#include "yacsl/memory/raw_memory.hpp"
#include "yacsl/testing/run.hpp"

static void test_allocator() {
  TestAllocator allocator;
  // NOLINTNEXTLINE(misc-const-correctness)
  auto mem = allocator.allocate({.size = 32, .align = 16});

  EXPECT(TestAllocator::PTR_LOGS.len == 1 &&
         TestAllocator::PTR_LOGS.ptr[0] == mem.data);
  check_logs("constructed 'allocator'\n", "allocated 32 bytes\n");

  allocator.deallocate(mem);

  EXPECT(TestAllocator::PTR_LOGS.len == 1 &&
         TestAllocator::PTR_LOGS.ptr[0] == mem.data);
  check_logs("", "deallocated 32 bytes\n");
}

int main() {
  run_test("allocator", test_allocator);
  return yacsl::testing::status() ? EXIT_SUCCESS : EXIT_FAILURE;
}
