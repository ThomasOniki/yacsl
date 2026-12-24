#include "test_utils.hpp"
#include "yacsl/json/json.hpp"
#include "yacsl/testing/expect.hpp"
#include <stdlib.h>

using yacsl::json::ParseError, yacsl::ranges::StringView, yacsl::json::Null;
using yacsl::testing::expect_eq;

static void test_parse_number() {
  using yacsl::json::parse_number;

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

static void test_parse_string() {
  using yacsl::json::parse_string, yacsl::containers::operator""_s;

  StringView json = "\"\"a";
  expect_eq(parse_string(&json), ""_s);
  expect_eq(json, "a");

  json = "\"b\"a";
  expect_eq(parse_string(&json), "b"_s);
  expect_eq(json, "a");

  json = R"("a\n\r\f\/\t\\\""a)";
  expect_eq(parse_string(&json), "a\n\r\f/\t\\\""_s);
  expect_eq(json, "a");

  json = R"("abc\u1234def"a)";
  expect_eq(parse_string(&json), "abc\u1234def"_s);
  expect_eq(json, "a");

  json = R"("abc\uaBcDdef"a)";
  expect_eq(parse_string(&json), "abc\uaBcDdef"_s);
  expect_eq(json, "a");

  json = "\"a";
  expect_eq(parse_string(&json), ParseError::Truncated);
  expect_eq(json, "\"a");

  json = "";
  expect_eq(parse_string(&json), ParseError::Truncated);
  expect_eq(json, "");

  json = R"("\z")";
  expect_eq(parse_string(&json), ParseError::InvalidEscape);
  expect_eq(json, R"("\z")");

  json = R"("\u123")";
  expect_eq(parse_string(&json), ParseError::InvalidEscape);
  expect_eq(json, R"("\u123")");

  json = R"("\u123NOT HEX")";
  expect_eq(parse_string(&json), ParseError::InvalidEscape);
  expect_eq(json, R"("\u123NOT HEX")");
}

static void test_parse_array() {
  using yacsl::json::parse_array, yacsl::json::Array, yacsl::json::Value,
      yacsl::containers::operator""_s;

  StringView json = "[1,2,3]a";
  expect_eq(parse_array(&json), Array<>{{1.0}, {2.0}, {3.0}});
  expect_eq(json, "a");

  json = "[  1  \r , \t 2,  \n 3 ]a";
  expect_eq(parse_array(&json), Array<>{{1.0}, {2.0}, {3.0}});
  expect_eq(json, "a");

  json = R"(["foo", "bar", "baz"]a)";
  expect_eq(parse_array(&json), Array<>{{"foo"_s}, {"bar"_s}, {"baz"_s}});
  expect_eq(json, "a");

  json = R"([123, "foo", ["bar", "baz"]]a)";
  expect_eq(parse_array(&json), Array<>{
                                    {123.0},
                                    {"foo"_s},
                                    {Array<>{
                                        {"bar"_s},
                                        {"baz"_s},
                                    }},
                                });
  expect_eq(json, "a");

  json = "[123, 456";
  expect_eq(parse_array(&json), ParseError::Truncated);
  expect_eq(json, "[123, 456");

  json = "[123, \"]";
  expect_eq(parse_array(&json), ParseError::Truncated);
  expect_eq(json, "[123, \"]");

  json = R"([123, "\z"])";
  expect_eq(parse_array(&json), ParseError::InvalidEscape);
  expect_eq(json, R"([123, "\z"])");

  json = "[\v1]a";
  expect_eq(parse_array(&json), ParseError::ExpectedValue);
  expect_eq(json, "[\v1]a");

  json = "1]a";
  expect_eq(parse_array(&json), ParseError::ExpectedLBracket);
  expect_eq(json, "1]a");

  json = "[1 1]a";
  expect_eq(parse_array(&json), ParseError::ExpectedComma);
  expect_eq(json, "[1 1]a");
}

static void test_parse_object() {
  using yacsl::json::parse_object, yacsl::json::Object, yacsl::json::Value,
      yacsl::containers::operator""_s;

  StringView json = R"({"foo":1,"bar":2,"baz":3}a)";

  expect_eq(parse_object(&json), Object<>{
                                     {"foo", {1.0}},
                                     {"bar", {2.0}},
                                     {"baz", {3.0}},
                                 });
  expect_eq(json, "a");

  json = R"({  "foo"  :
	1  ,  "bar" :		2, "baz":3 }a)";
  expect_eq(parse_object(&json), Object<>{
                                     {"foo", {1.0}},
                                     {"bar", {2.0}},
                                     {"baz", {3.0}},
                                 });
  expect_eq(json, "a");

  json = " {\"foo\": 123}";
  expect_eq(parse_object(&json), ParseError::ExpectedLBrace);
  expect_eq(json, " {\"foo\": 123}");

  json = "{1:2}";
  expect_eq(parse_object(&json), ParseError::ExpectedQuote);
  expect_eq(json, "{1:2}");

  json = R"({"foo":null, "bar": {"baz": true, "bat": false}})";
  expect_eq(parse_object(&json), Object<>{
                                     {"foo", {Null{}}},
                                     {"bar",
                                      {Object<>{
                                          {"baz", {true}},
                                          {"bat", {false}},
                                      }}},
                                 });
}

int main() {
  run_test("parse_number", test_parse_number);
  run_test("parse_string", test_parse_string);
  run_test("parse_array", test_parse_array);
  run_test("parse_object", test_parse_object);
  return yacsl::testing::status() ? EXIT_SUCCESS : EXIT_FAILURE;
}
