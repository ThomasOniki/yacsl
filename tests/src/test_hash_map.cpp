#include <stdlib.h>
#include <string.h>

#include "test_utils.hpp"
#include "yacsl/containers/hash.hpp"
#include "yacsl/containers/hash_map.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/testing/run.hpp"
#include "yacsl/containers/option.hpp"
#include "yacsl/containers/result.hpp"

using yacsl::containers::HashMap;

namespace {
struct Key {
  explicit Key(char const* name_init = "key") noexcept
      : tracker(name_init), name(name_init) {}
  SMFTracker  tracker;
  char const* name;

  constexpr bool operator==(this Key const& lhs, Key const& rhs) noexcept {
    return strcmp(lhs.name, rhs.name) == 0;
  }
};
} // namespace

template <typename SizeT> struct yacsl::containers::Hash<Key, SizeT> {
  SizeT operator()(this Hash /*self*/, Key const& key) noexcept {
    return static_cast<SizeT>(strlen(key.name)) ^
           static_cast<SizeT>(key.name[0]);
  }
};

static void test_insert() {
  auto map    = HashMap<Key, SMFTracker, 0, TestAllocator>(16);
  auto key1   = Key("key1");
  auto key2   = Key("key2");
  auto value2 = SMFTracker("value2");
  clear_logs();

  map.insert(key1, "value1");

  EXPECT_STREQ(SMFTracker::LOGS.ptr, "copy constructed 'key1'\n"
                                     "constructed 'value1'\n");
  EXPECT_STREQ(TestAllocator::LOGS.ptr, "");
  clear_logs();

  auto result1 =
      map.try_insert(yacsl::memory::move(key2), SMFTracker("value2"));
  EXPECT(result1.is_value());
  if (result1.is_value()) {
    EXPECT_STREQ(result1.value_unchecked()._name.ptr, "value2 (moved)");
  }

  EXPECT_STREQ(SMFTracker::LOGS.ptr, "constructed 'value2'\n"
                                     "move constructed 'key2'\n"
                                     "move constructed 'value2'\n"
                                     "destroyed 'value2'\n");
  EXPECT_STREQ(TestAllocator::LOGS.ptr, "");
  clear_logs();

  auto result2 = map.try_insert(Key("key2"), SMFTracker("value2"));
  EXPECT(result2.is_error());
  if (result2.is_error()) {
    EXPECT_STREQ(result2.error()._name.ptr, "value2 (moved)");
    if (result1.is_value()) {
      EXPECT(&result1.value_unchecked() == &result2.error_unchecked());
    }
  }

  EXPECT_STREQ(SMFTracker::LOGS.ptr, "constructed 'key2'\n"
                                     "constructed 'value2'\n"
                                     "destroyed 'value2'\n"
                                     "destroyed 'key2'\n");
  EXPECT_STREQ(TestAllocator::LOGS.ptr, "");
}

static void test_get() {
  auto        map    = HashMap<Key, SMFTracker, 0, TestAllocator>(16);
  SMFTracker& value1 = map.insert(Key("key1"), "value1");
  map.insert(Key("key2"), "value2");
  map.insert(Key("longer key"), "value3");
  clear_logs();

  auto opt = map.get_option(Key("key1"));
  EXPECT(opt.is_value());
  if (opt.is_value()) {
    EXPECT(opt.value_unchecked() == SMFTracker("value1"));
    EXPECT(&opt.value_unchecked() == &value1);
    EXPECT(map.get(Key("key1")) == SMFTracker("value1"));
    EXPECT(map.get_unchecked(Key("key1")) == SMFTracker("value1"), );
  }
  opt = map.get_option(Key("key2"));
  EXPECT(opt.is_value() && opt.value_unchecked() == SMFTracker("value2"));
  opt = map.get_option(Key("longer key"));
  EXPECT(opt.is_value() && opt.value_unchecked() == SMFTracker("value3"));
}

static void test_remove() {
  auto map = HashMap<Key, SMFTracker, 0, TestAllocator>(16);
  map.insert(Key("key1"), "value1");
  map.insert(Key("key2"), "value2");
  map.insert(Key("removed key1"), "removed value1");
  map.insert(Key("removed key2"), "removed value2");
  map.insert(Key("longer key"), "value3");
  EXPECT(map.remove(Key("removed key1")) ==
         SMFTracker("removed value1 (moved)"));
  EXPECT(map.remove_unchecked(Key("removed key2")) ==
         SMFTracker("removed value2 (moved)"));
  clear_logs();

  EXPECT(map.try_remove(Key("key that never existed")).is_nil());

  auto opt = map.get_option(Key("key1"));
  EXPECT(opt.is_value() && opt.value_unchecked() == SMFTracker("value1"));
  auto removedopt = map.try_remove(Key("key1"));
  EXPECT(removedopt.is_value() &&
         removedopt.value_unchecked() == SMFTracker("value1 (moved) (moved)"));
  EXPECT(map.get_option(Key("key1")).is_nil());
  EXPECT(map.try_remove(Key("key1")).is_nil());

  EXPECT(map.get_option(Key("removed key1")).is_nil());
  EXPECT(map.get_option(Key("removed key2")).is_nil());

  opt = map.get_option(Key("key2"));
  EXPECT(opt.is_value() && opt.value_unchecked() == SMFTracker("value2"));
  opt = map.get_option(Key("longer key"));
  EXPECT(opt.is_value() && opt.value_unchecked() == SMFTracker("value3"));
}

static void test_iter() {
  auto map    = HashMap<Key, SMFTracker, 0, TestAllocator>(16);
  auto value2 = SMFTracker("value2");
  map.insert(Key("key1"), "value1");
  map.insert(Key("key2"), value2);
  map.insert(Key("longer key"), SMFTracker("value3"));
  clear_logs();

  bool found1 = false;
  bool found2 = false;
  bool found3 = false;

  for (auto&& [key, value] : map) {
    if (key == Key("key1")) {
      EXPECT(value == SMFTracker("value1"), "value.name = %s\n",
             value._name.ptr);
      EXPECT(!found1);
      found1 = true;
    } else if (key == Key("key2")) {
      EXPECT(value == SMFTracker("value2 (copy)"), "value.name = %s\n",
             value._name.ptr);
      EXPECT(!found2);
      found2 = true;
    } else {
      EXPECT(key == Key("longer key"), "key.name = %s\n",
             key.tracker._name.ptr);
      EXPECT(value == SMFTracker("value3 (moved)"), "value.name = %s\n",
             value._name.ptr);
      EXPECT(!found3);
      found3 = true;
    }
  }
  EXPECT(found1);
  EXPECT(found2);
  EXPECT(found3);
}

int main() {
  run_test("insert", test_insert);
  run_test("get", test_get);
  run_test("remove", test_remove);
  run_test("begin/end", test_iter);
  return yacsl::testing::status() ? EXIT_SUCCESS : EXIT_FAILURE;
}
