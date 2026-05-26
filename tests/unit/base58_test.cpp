#include <catch2/catch_test_macros.hpp>
#include "base58.h"

using namespace common;

TEST_CASE("Base58 encoding", "[base58]")
{
  SECTION("Empty input")
  {
    REQUIRE(Base58::encode({}).empty());
  }

  SECTION("Single zero")
  {
    std::vector<uint8_t> data = {0x00};
    REQUIRE(Base58::encode(data) == "1");
  }

  SECTION("Multiple leading zeros")
  {
    std::vector<uint8_t> data = {0x00, 0x00};
    REQUIRE(Base58::encode(data) == "11");
  }

  SECTION("Leading zeros with data")
  {
    std::vector<uint8_t> data = {0x00, 0x00, 0x01};
    REQUIRE(Base58::encode(data).starts_with("11"));
  }
}

TEST_CASE("Base58 roundtrip", "[base58]")
{
  SECTION("Empty data")
  {
    auto encoded = Base58::encode({});
    auto decoded = Base58::decode(encoded);
    REQUIRE(decoded.empty());
  }

  SECTION("Small data")
  {
    std::vector<uint8_t> original = {0x01, 0x02, 0x03};
    auto encoded = Base58::encode(original);
    auto decoded = Base58::decode(encoded);
    REQUIRE(decoded == original);
  }

  SECTION("16 bytes")
  {
    std::vector<uint8_t> original = {
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
    auto encoded = Base58::encode(original);
    auto decoded = Base58::decode(encoded);
    REQUIRE(decoded == original);
  }

  SECTION("32 bytes")
  {
    std::vector<uint8_t> original(32, 0x42);
    auto encoded = Base58::encode(original);
    auto decoded = Base58::decode(encoded);
    REQUIRE(decoded == original);
  }

  SECTION("Leading zeros preserved")
  {
    std::vector<uint8_t> original = {0x00, 0x00, 0x01, 0x02, 0x03};
    auto encoded = Base58::encode(original);
    auto decoded = Base58::decode(encoded);
    REQUIRE(decoded == original);
  }
}

TEST_CASE("Base58 decode invalid", "[base58]")
{
  SECTION("Invalid characters throw")
  {
    REQUIRE_THROWS(Base58::decode("0OIl"));
  }
}