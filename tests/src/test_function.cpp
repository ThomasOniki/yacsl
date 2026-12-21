#include <stdio.h>
#include <stdlib.h>

#include "test_utils.hpp"
#include "yacsl/containers/function.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/testing/run.hpp"

static void test_function_runs() {
  bool                                ran = false;
  yacsl::containers::Function<void()> func([&ran] { ran = true; });

  EXPECT(!ran);
  func();
  EXPECT(ran);
}

static void test_moved_lambda() {
  {
    // test must be non-to const be moved.
    // NOLINTNEXTLINE(misc-const-correctness)
    auto test1 = SMFTracker("test1");

    check_logs("constructed 'test1'\n");

    auto lambda = [test1](int value) { return value * 2; };

    check_logs("copy constructed 'test1'\n");

    yacsl::containers::Function<int(int), 0, TestAllocator> func =
        yacsl::memory::move(lambda);

    char buf[64];
    snprintf(buf, 64, "allocated %zu bytes\n", sizeof(SMFTracker));
    check_logs("constructed 'allocator'\n"
               "move constructed 'test1 (copy)'\n",
               buf);

    EXPECT(func(10) == 20);
  }

  char buf[64];
  snprintf(buf, 64, "deallocated %zu bytes\n", sizeof(SMFTracker));

  check_logs("destroyed 'test1 (copy) (moved)'\n"
             "destroyed 'allocator'\n"
             "destroyed 'test1 (copy)'\n"
             "destroyed 'test1'\n",
             buf);
}

static void test_copied_lambda() {
  {
    auto const test2 = SMFTracker("test2");
    check_logs("constructed 'test2'\n");

    auto lambda = [test2] { (void)test2; };
    check_logs("copy constructed 'test2'\n");

    yacsl::containers::Function<void(), sizeof(SMFTracker), TestAllocator> const
        func = lambda;

    check_logs("constructed 'allocator'\n"
               "copy constructed 'test2 (copy)'\n");
  }
  check_logs("destroyed 'test2 (copy) (copy)'\n"
             "destroyed 'allocator'\n"
             "destroyed 'test2 (copy)'\n"
             "destroyed 'test2'\n");
}

static void test_ref_capture_lamdba() {
  {
    auto test3 = SMFTracker("test3");
    check_logs("constructed 'test3'\n");

    auto lambda = [&test3] { (void)test3; };
    check_logs("");

    yacsl::containers::Function<void()> const func(lambda);
    check_logs("");
  }
  check_logs("destroyed 'test3'\n");
}

int main() {
  run_test("function runs", test_function_runs);
  run_test("moved lambda", test_moved_lambda);
  run_test("copied lambda", test_copied_lambda);
  run_test("ref capture lambda", test_ref_capture_lamdba);
  return yacsl::testing::status() ? EXIT_SUCCESS : EXIT_FAILURE;
}
