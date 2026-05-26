#include <catch2/catch_test_macros.hpp>
#include "hex.h"

using namespace common;

TEST_CASE("Hex encoding", "[hex]")
{
  SECTION("Empty input")
  {
    REQUIRE(Hex::encode({}).empty());
  }

  SECTION("Single byte")
  {
    std::vector<uint8_t> data = {0xFF};
    REQUIRE(Hex::encode(data) == "ff");
  }

  SECTION("Multiple bytes")
  {
    std::vector<uint8_t> data = {0xDE, 0xAD, 0xBE, 0xEF};
    REQUIRE(Hex::encode(data) == "deadbeef");
  }

  SECTION("Zero bytes")
  {
    std::vector<uint8_t> data = {0x00, 0x00, 0x00};
    REQUIRE(Hex::encode(data) == "000000");
  }

  SECTION("Full range")
  {
    std::vector<uint8_t> data = {0x00, 0x7F, 0x80, 0xFF};
    REQUIRE(Hex::encode(data) == "007f80ff");
  }
}

TEST_CASE("Hex decoding", "[hex]")
{
  SECTION("Empty string")
  {
    auto result = Hex::decode("");
    REQUIRE(result.has_value());
    REQUIRE(result->empty());
  }

  SECTION("Lowercase valid")
  {
    auto result = Hex::decode("deadbeef");
    REQUIRE(result.has_value());
    std::vector<uint8_t> expected = {0xDE, 0xAD, 0xBE, 0xEF};
    REQUIRE(*result == expected);
  }

  SECTION("Uppercase valid")
  {
    auto result = Hex::decode("DEADBEEF");
    REQUIRE(result.has_value());
    std::vector<uint8_t> expected = {0xDE, 0xAD, 0xBE, 0xEF};
    REQUIRE(*result == expected);
  }

  SECTION("Mixed case valid")
  {
    auto result = Hex::decode("DeadBeef");
    REQUIRE(result.has_value());
    std::vector<uint8_t> expected = {0xDE, 0xAD, 0xBE, 0xEF};
    REQUIRE(*result == expected);
  }

  SECTION("Odd length fails")
  {
    REQUIRE(!Hex::decode("abc").has_value());
  }

  SECTION("Invalid characters fail")
  {
    REQUIRE(!Hex::decode("xyz").has_value());
    REQUIRE(!Hex::decode("ghij").has_value());
  }
}

TEST_CASE("Hex validation", "[hex]")
{
  REQUIRE(Hex::is_valid(""));
  REQUIRE(Hex::is_valid("abcd"));
  REQUIRE(Hex::is_valid("ABCD"));
  REQUIRE(Hex::is_valid("1234"));
  REQUIRE(Hex::is_valid("abcdef0123456789"));
  REQUIRE(!Hex::is_valid("abc"));  // odd
  REQUIRE(!Hex::is_valid("xyz"));  // invalid chars
  REQUIRE(!Hex::is_valid("ab g")); // space
}