#include <stdlib.h>

#include "test_utils.hpp"
#include "yacsl/containers/option.hpp"
#include "yacsl/containers/union.hpp"
#include "yacsl/meta/same_as.hpp"
#include "yacsl/testing/run.hpp"
#include "yacsl/utils/nil.hpp"
#include "yacsl/memory/lifetimes.hpp"

using yacsl::containers::Union;

[[maybe_unused]]
// NOLINTNEXTLINE(misc-const-correctness)
static void test_return_types(Union<char>& union1, Union<char> const& union2) {
  using yacsl::meta::SameAs, yacsl::containers::Option, yacsl::memory::move;

  static_assert(SameAs<decltype(union1.get<0>()), char&>);
  static_assert(SameAs<decltype(move(union1).get<0>()), char&&>);
  static_assert(SameAs<decltype(union2.get<0>()), char const&>);
  static_assert(SameAs<decltype(move(union2).get<0>()), char const&&>);

  static_assert(SameAs<decltype(union1.get_unchecked<0>()), char&>);
  static_assert(SameAs<decltype(move(union1).get_unchecked<0>()), char&&>);
  static_assert(SameAs<decltype(union2.get_unchecked<0>()), char const&>);
  static_assert(
      SameAs<decltype(move(union2).get_unchecked<0>()), char const&&>);

  static_assert(SameAs<decltype(union1.get_option<0>()), Option<char&>>);
  static_assert(SameAs<decltype(move(union1).get_option<0>()), Option<char&&>>);
  static_assert(SameAs<decltype(union2.get_option<0>()), Option<char const&>>);
  static_assert(
      SameAs<decltype(move(union2).get_option<0>()), Option<char const&&>>);

  static_assert(SameAs<decltype(union1.emplace<0>('a')), char&>);

  int num = 10;
  // NOLINTBEGIN(clang-analyzer-deadcode.DeadStores)
  auto const lambda1 = [&num](auto const& /*value*/) -> int { return num; };
  auto const lambda2 = [&num](auto const& /*value*/) -> int& { return num; };
  auto const lambda3 = [&num](auto const& /*value*/) -> int&& {
    return yacsl::memory::move(num);
  };
  // NOLINTEND(clang-analyzer-deadcode.DeadStores)

  static_assert(SameAs<decltype(union2.visit(lambda1)), int>);
  static_assert(SameAs<decltype(union2.visit(lambda2)), int&>);
  static_assert(SameAs<decltype(union2.visit(lambda3)), int&&>);

  static_assert(SameAs<decltype(union2.visit_unchecked(lambda1)), int>);
  static_assert(SameAs<decltype(union2.visit_unchecked(lambda2)), int&>);
  static_assert(SameAs<decltype(union2.visit_unchecked(lambda3)), int&&>);

  static_assert(SameAs<decltype(union2.visit_option(lambda1)), Option<int>>);
  static_assert(SameAs<decltype(union2.visit_option(lambda2)), Option<int&>>);
  static_assert(SameAs<decltype(union2.visit_option(lambda3)), Option<int&&>>);
}

namespace {
struct A {
  explicit constexpr A(int init_value = 0)
      : smf_tracker("A"), value(init_value) {}

  constexpr bool operator==(this A const& self, A const& other) noexcept {
    return self.value == other.value;
  }

  SMFTracker smf_tracker;
  int        value;
};
struct B {
  explicit constexpr B(int init_value = 0)
      : smf_tracker("B"), value(init_value) {}

  constexpr bool operator==(this B const&, B const&) noexcept = default;

  SMFTracker smf_tracker;
  int        value;
};
} // namespace

static void test_emplace() {
  {
    Union<A, B> test = yacsl::utils::NIL;
    EXPECT_STREQ(SMFTracker::LOGS.ptr, "");

    B const& emplaced = test.emplace<1>(70);
    EXPECT_STREQ(SMFTracker::LOGS.ptr, "constructed 'B'\n");
    EXPECT(emplaced.value == 70);
    clear_logs();

    test.emplace<0>();
    EXPECT_STREQ(SMFTracker::LOGS.ptr, "destroyed 'B'\n"
                                       "constructed 'A'\n");
    clear_logs();

    test.emplace<A>();
    EXPECT_STREQ(SMFTracker::LOGS.ptr, "destroyed 'A'\n"
                                       "constructed 'A'\n");
    clear_logs();
  }
  EXPECT_STREQ(SMFTracker::LOGS.ptr, "destroyed 'A'\n");
}

static void test_is_a() {
  auto test = Union<A, A, B, B>::create<0>();
  EXPECT(test.is_a<A>());
  EXPECT(!test.is_a<A&>() && !test.is_a<A&&>());
  EXPECT(!test.is_a<const A>() && !test.is_a<const A&>() &&
         !test.is_a<const A&&>());
  EXPECT(!test.is_a<B>());
  test.emplace<1>();
  EXPECT(test.is_a<A>());
  EXPECT(!test.is_a<B>());
  test.emplace<2>();
  EXPECT(!test.is_a<A>());
  EXPECT(test.is_a<B>());
  test.emplace<3>();
  EXPECT(!test.is_a<A>());
  EXPECT(test.is_a<B>());
  test = yacsl::utils::NIL;
  EXPECT(!test.is_a<A>());
  EXPECT(!test.is_a<B>());
}

static void test_get() {
  {
    auto test = Union<A, B>::create<A>(42);
    EXPECT(test.get<0>().value == 42);
    test.emplace<0>(5);
    A& ref = test.get<0>();
    EXPECT(&ref == &test.get<A>());
    EXPECT(ref.value == 5);
    ref.value = 43;
    EXPECT(ref.value == 43);
    EXPECT(test.get<A>().value == 43);
    test.emplace<1>(44);
    EXPECT(test.get<1>().value == 44);
    ref = test.emplace<A>(45);
    EXPECT(test.get_unchecked<0>().value == 45);
    EXPECT(test.get_unchecked<A>().value == 45);
    EXPECT(test.get_option<0>().is_value());
    EXPECT(test.get_option<0>().value().value == 45);
    EXPECT(test.get_option<A>().value().value == 45);
    EXPECT(test.get_option<1>().is_nil());
    EXPECT(test.get_option<B>().is_nil());
    ref.value = 46;
    EXPECT(test.get<0>().value == 46);
  }

  EXPECT_STREQ(SMFTracker::LOGS.ptr, "constructed 'A'\n"
                                     "destroyed 'A'\n"
                                     "constructed 'A'\n"
                                     "destroyed 'A'\n"
                                     "constructed 'B'\n"
                                     "destroyed 'B'\n"
                                     "constructed 'A'\n"
                                     "destroyed 'A'\n");
}

static void test_visit() {
  Union<A, B> test = yacsl::utils::NIL;
  test.emplace<0>(42);
  int set_by_visit = 0;
  test.visit([&set_by_visit](auto&& value) {
    set_by_visit = value.value;
    value.value  = 43;
  });
  EXPECT(set_by_visit == 42);
  EXPECT(test.get<0>().value == 43);

  EXPECT(test.visit([](auto&& value) { return value.value++; }) == 43);
  EXPECT(test.get<0>().value == 44);

  EXPECT(test.visit_option([](auto&& value) { return value.value++; }) == 44);
  EXPECT(test.get<0>().value == 45);

  EXPECT(test.visit_unchecked([](auto&& value) { return value.value++; }) ==
         45);
  EXPECT(test.get<0>().value == 46);

  test = yacsl::utils::NIL;
  EXPECT(test.visit_option([](auto&& /*value*/) { return 0; }).is_nil(),
         "test.index(): %zu\n", test.index());
}

static void test_copy() {
  {
    Union<A, B> test1 = yacsl::utils::NIL;
    Union<A, B> test2 = test1;
    EXPECT_STREQ(SMFTracker::LOGS.ptr, "");
    test1 = test2;
    EXPECT_STREQ(SMFTracker::LOGS.ptr, "");
    test2.emplace<0>(42);
    test1 = test2;
    EXPECT_STREQ(SMFTracker::LOGS.ptr, "constructed 'A'\n"
                                       "copy constructed 'A'\n");
    clear_logs();
    Union<A, B> test3 = test1;
    EXPECT_STREQ(SMFTracker::LOGS.ptr, "copy constructed 'A (copy)'\n");
    clear_logs();
    EXPECT(test3.get<0>().value == 42);
  }
  EXPECT_STREQ(SMFTracker::LOGS.ptr, "destroyed 'A (copy) (copy)'\n"
                                     "destroyed 'A'\n"
                                     "destroyed 'A (copy)'\n");
}

static void test_move() {
  {
    Union<A, B> src0 = yacsl::utils::NIL;
    Union<A, B> dst0 = yacsl::memory::move(src0);
    EXPECT_STREQ(SMFTracker::LOGS.ptr, "");
    Union<A, B> src1 = yacsl::utils::NIL;
    dst0             = yacsl::memory::move(src1);
    EXPECT_STREQ(SMFTracker::LOGS.ptr, "");
    Union<A, B> src2 = Union<A, B>::create<A>(42);
    dst0             = yacsl::memory::move(src2);
    EXPECT_STREQ(SMFTracker::LOGS.ptr, "constructed 'A'\n"
                                       "move constructed 'A'\n"
                                       "destroyed 'A'\n");
    clear_logs();
    Union<A, B> src3 = Union<A, B>::create<A>(42);
    Union<A, B> dst1 = yacsl::memory::move(src3);
    EXPECT_STREQ(SMFTracker::LOGS.ptr, "constructed 'A'\n"
                                       "move constructed 'A'\n"
                                       "destroyed 'A'\n");
    clear_logs();
    EXPECT(dst0.get<0>().value == 42);
    EXPECT(dst1.get<0>().value == 42);
  }
  EXPECT_STREQ(SMFTracker::LOGS.ptr, "destroyed 'A (moved)'\n"
                                     "destroyed 'A (moved)'\n");
}

static void test_eq_op() {
  Union<A, B> test1 = yacsl::utils::NIL;
  auto        test2 = A(2);
  EXPECT(test1 != test2);
  test1.emplace<A>(1);
  EXPECT(test1 != test2);
  test1.emplace<A>(2);
  EXPECT(test1 == test2);
  test1.emplace<B>(2);
  EXPECT(test1 != test2);
}

int main() {
  run_test("emplace", test_emplace);
  run_test("is_a", test_is_a);
  run_test("get", test_get);
  run_test("visit", test_visit);
  run_test("copy", test_copy);
  run_test("move", test_move);
  run_test("equal operator", test_eq_op);
  return yacsl::testing::status() ? EXIT_SUCCESS : EXIT_FAILURE;
}
