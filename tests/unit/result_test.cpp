#include <catch2/catch_test_macros.hpp>
#include "result.h"

using namespace common;

TEST_CASE("Result holds value on success", "[result]")
{
  SECTION("Integer value")
  {
    auto r = Result<int>::ok(42);
    REQUIRE(r.is_ok());
    REQUIRE(!r.is_err());
    REQUIRE(r.value() == 42);
    REQUIRE(r.value_or(0) == 42);
    REQUIRE(static_cast<bool>(r));
  }

  SECTION("String value")
  {
    auto r = Result<std::string>::ok("hello");
    REQUIRE(r.is_ok());
    REQUIRE(r.value() == "hello");
  }
}

TEST_CASE("Result holds error on failure", "[result]")
{
  SECTION("String error")
  {
    auto r = Result<int>::err("something broke");
    REQUIRE(!r.is_ok());
    REQUIRE(r.is_err());
    REQUIRE(r.error() == "something broke");
    REQUIRE(r.value_or(99) == 99);
    REQUIRE(!static_cast<bool>(r));
  }

  SECTION("Empty error")
  {
    auto r = Result<int>::err("");
    REQUIRE(r.is_err());
    REQUIRE(r.error().empty());
  }
}

TEST_CASE("Result move semantics", "[result]")
{
  SECTION("Move value")
  {
    auto r1 = Result<std::string>::ok("movable");
    auto r2 = std::move(r1);
    REQUIRE(r2.is_ok());
    REQUIRE(r2.value() == "movable");
  }

  SECTION("Move error")
  {
    auto r1 = Result<int>::err("failed");
    auto r2 = std::move(r1);
    REQUIRE(r2.is_err());
    REQUIRE(r2.error() == "failed");
  }
}

TEST_CASE("Result value_or fallback", "[result]")
{
  SECTION("Returns value when ok")
  {
    auto r = Result<int>::ok(10);
    REQUIRE(r.value_or(99) == 10);
  }

  SECTION("Returns fallback when err")
  {
    auto r = Result<int>::err("nope");
    REQUIRE(r.value_or(99) == 99);
  }
}