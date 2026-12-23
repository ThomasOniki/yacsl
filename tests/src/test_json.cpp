#include "test_utils.hpp"
#include "yacsl/json/json.hpp"
#include "yacsl/testing/expect.hpp"
#include <stdlib.h>

using yacsl::json::parse_number;
using yacsl::json::ParseError, yacsl::ranges::StringView;
using yacsl::testing::expect_eq;

static void test_parse_number() {
  StringView json = "123a";
  expect_eq(parse_number<float>(&json), 123.0F);
  expect_eq(json, "a");

  json = "123a";
  expect_eq(parse_number<short>(&json), short{123});
  expect_eq(json, "a");

  json = "a123";
  expect_eq(parse_number<int>(&json), ParseError::ExpectedDigit);
  expect_eq(json, "a123");

  json = "-456a";
  expect_eq(parse_number<float>(&json), -456.0F);
  expect_eq(json, "a");

  json = "-10.5a";
  expect_eq(parse_number<float>(&json), -10.5F);
  expect_eq(json, "a");

  json = "1.5e3a";
  expect_eq(parse_number<float>(&json), 1500.0F);
  expect_eq(json, "a");

  json = "-1.5E3a";
  expect_eq(parse_number<float>(&json), -1500.0F);
  expect_eq(json, "a");

  json = "1.5e-3a";
  expect_eq(parse_number<float>(&json), 0.0015F);
  expect_eq(json, "a");

  json = "-1.5E-3a";
  expect_eq(parse_number<float>(&json), -0.0015F);
  expect_eq(json, "a");

  json = "";
  expect_eq(parse_number<long>(&json), ParseError::Truncated);
  expect_eq(json, "");

  json = "a";
  expect_eq(parse_number<long>(&json), ParseError::ExpectedDigit);
  expect_eq(json, "a");

  json = "-";
  expect_eq(parse_number<long>(&json), ParseError::Truncated);
  expect_eq(json, "-");

  json = "-a";
  expect_eq(parse_number<long>(&json), ParseError::ExpectedDigit);
  expect_eq(json, "-a");

  json = "0123";
  expect_eq(parse_number<unsigned long>(&json), ParseError::LeadingZero);
  expect_eq(json, "0123");

  json = "1.";
  expect_eq(parse_number<float>(&json), ParseError::Truncated);
  expect_eq(json, "1.");

  json = "1.a";
  expect_eq(parse_number<float>(&json), ParseError::ExpectedDigit);
  expect_eq(json, "1.a");

  json = "-1.";
  expect_eq(parse_number<float>(&json), ParseError::Truncated);
  expect_eq(json, "-1.");

  json = "-1.a";
  expect_eq(parse_number<float>(&json), ParseError::ExpectedDigit);
  expect_eq(json, "-1.a");

  json = "1.5Ea";
  expect_eq(parse_number<float>(&json), ParseError::ExpectedDigit);
  expect_eq(json, "1.5Ea");
}

int main() {
  run_test("parse_number", test_parse_number);
  return yacsl::testing::status() ? EXIT_SUCCESS : EXIT_FAILURE;
}
