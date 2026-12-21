#include <stdio.h>
#include <stdlib.h>

#include "test_utils.hpp"
#include "yacsl/containers/function.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/testing/run.hpp"

using yacsl::containers::Function;

static void test_function_runs() {
  bool             ran = false;
  Function<void()> func([&ran] { ran = true; });

  EXPECT(!ran);
  func();
  EXPECT(ran);
}

static void test_copy_ctor() noexcept {
  {
    auto tracker = SMFTracker("tracker");
    check_logs("constructed 'tracker'\n");

    auto lambda = [tracker] -> char* { return tracker._name.ptr; };
    check_logs("copy constructed 'tracker'\n");

    using Fn = Function<char const*(), sizeof(SMFTracker), TestAllocator>;

    Fn func1 = lambda;
    EXPECT_STREQ(func1(), "tracker (copy) (copy)");
    check_logs("constructed 'allocator'\n"
               "copy constructed 'tracker (copy)'\n");

    Fn func2 = func1;
    EXPECT_STREQ(func2(), "tracker (copy) (copy) (copy)");
    check_logs("copy constructed 'allocator'\n"
               "copy constructed 'tracker (copy) (copy)'\n");
  }
  check_logs("destroyed 'tracker (copy) (copy) (copy)'\n"
             "destroyed 'allocator (copy)'\n"
             "destroyed 'tracker (copy) (copy)'\n"
             "destroyed 'allocator'\n"
             "destroyed 'tracker (copy)'\n"
             "destroyed 'tracker'\n");
}

static void test_move_ctor() noexcept {
  {
    auto tracker = SMFTracker("tracker");
    check_logs("constructed 'tracker'\n");

    auto lambda = [tracker] { return tracker._name.ptr; };
    check_logs("copy constructed 'tracker'\n");

    using Fn = Function<char const*(), sizeof(SMFTracker), TestAllocator>;

    Fn func1 = yacsl::memory::move(lambda);
    EXPECT_STREQ(func1(), "tracker (copy) (moved)");
    check_logs("constructed 'allocator'\n"
               "move constructed 'tracker (copy)'\n");

    Fn func2 = yacsl::memory::move(func1);
    EXPECT_STREQ(func2(), "tracker (copy) (moved) (moved)");
    check_logs("move constructed 'allocator'\n"
               "move constructed 'tracker (copy) (moved)'\n"
               "destroyed 'tracker (copy) (moved)'\n");
  }
  check_logs("destroyed 'tracker (copy) (moved) (moved)'\n"
             "destroyed 'allocator (moved)'\n"
             "destroyed 'allocator'\n"
             "destroyed 'tracker (copy)'\n"
             "destroyed 'tracker'\n");
}

static void test_copy_assign() noexcept {
  auto tracker1 = SMFTracker("tracker1");
  auto tracker2 = SMFTracker("tracker2");

  auto lamdba1 = [tracker1] { return tracker1._name.ptr; };
  auto lamdba2 = [tracker2] { return tracker2._name.ptr; };

  using Fn = Function<char const*(), sizeof(SMFTracker), TestAllocator>;
  Fn fn1   = lamdba1;
  Fn fn2   = lamdba2;
  clear_logs();

  fn1 = fn2;
  check_logs("destroyed 'tracker1 (copy) (copy)'\n"
             "copy assigned 'allocator'\n"
             "copy constructed 'tracker2 (copy) (copy)'\n");
}

static void test_move_assign() noexcept {
  auto tracker1 = SMFTracker("tracker1");
  auto tracker2 = SMFTracker("tracker2");

  auto lamdba1 = [tracker1] { return tracker1._name.ptr; };
  auto lamdba2 = [tracker2] { return tracker2._name.ptr; };

  using Fn = Function<char const*(), sizeof(SMFTracker), TestAllocator>;
  Fn fn1   = lamdba1;
  Fn fn2   = lamdba2;
  clear_logs();

  fn1 = yacsl::memory::move(fn2);
  check_logs("destroyed 'tracker1 (copy) (copy)'\n"
             "move assigned 'allocator'\n"
             "move constructed 'tracker2 (copy) (copy)'\n"
             "destroyed 'tracker2 (copy) (copy)'\n");
}

static void test_ref_capture_lamdba() {
  {
    auto test3 = SMFTracker("test3");
    check_logs("constructed 'test3'\n");

    auto lambda = [&test3] { (void)test3; };
    check_logs("");

    Function<void()> const func(lambda);
    check_logs("");
  }
  check_logs("destroyed 'test3'\n");
}

int main() {
  run_test("function runs", test_function_runs);
  run_test("copy constructor", test_copy_ctor);
  run_test("move constructor", test_move_ctor);
  run_test("copy assignment", test_copy_assign);
  run_test("move assignment", test_move_assign);
  run_test("ref capture lambda", test_ref_capture_lamdba);
  return yacsl::testing::status() ? EXIT_SUCCESS : EXIT_FAILURE;
}
