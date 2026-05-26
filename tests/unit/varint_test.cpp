#include <catch2/catch_test_macros.hpp>
#include "varint.h"

using namespace common;

TEST_CASE("Varint encoding", "[varint]")
{
  SECTION("Zero")
  {
    auto encoded = Varint::encode(0);
    REQUIRE(encoded.size() == 1);
    REQUIRE(encoded[0] == 0x00);
  }

  SECTION("One")
  {
    auto encoded = Varint::encode(1);
    REQUIRE(encoded.size() == 1);
    REQUIRE(encoded[0] == 0x01);
  }

  SECTION("Max single byte")
  {
    auto encoded = Varint::encode(127);
    REQUIRE(encoded.size() == 1);
    REQUIRE(encoded[0] == 0x7F);
  }

  SECTION("Two-byte boundary")
  {
    auto encoded = Varint::encode(128);
    REQUIRE(encoded.size() == 2);
    REQUIRE(encoded[0] == 0x80);
    REQUIRE(encoded[1] == 0x01);
  }

  SECTION("Two-byte max")
  {
    auto encoded = Varint::encode(16383);
    REQUIRE(encoded.size() == 2);
    REQUIRE(encoded[0] == 0xFF);
    REQUIRE(encoded[1] == 0x7F);
  }

  SECTION("Three-byte boundary")
  {
    auto encoded = Varint::encode(16384);
    REQUIRE(encoded.size() == 3);
  }
}

TEST_CASE("Varint roundtrip", "[varint]")
{
  std::vector<uint64_t> test_values = {
      0, 1, 127, 128, 255, 256,
      65535, 65536, 0xFFFFFFFF,
      0x100000000, 0xFFFFFFFFFFFFFFFF};

  for (auto value : test_values)
  {
    auto encoded = Varint::encode(value);
    auto decoded = Varint::decode(encoded);

    INFO("Value: " << value);
    REQUIRE(decoded.has_value());
    REQUIRE(decoded->first == value);
    REQUIRE(decoded->second == encoded.size());
  }
}

TEST_CASE("Varint decode invalid", "[varint]")
{
  SECTION("Empty input")
  {
    REQUIRE(!Varint::decode({}).has_value());
  }

  SECTION("Truncated")
  {
    std::vector<uint8_t> data = {0x80};
    REQUIRE(!Varint::decode(data).has_value());
  }

  SECTION("Too long")
  {
    std::vector<uint8_t> data(11, 0x80);
    REQUIRE(!Varint::decode(data).has_value());
  }
}

TEST_CASE("Varint encoded size", "[varint]")
{
  REQUIRE(Varint::encoded_size(0) == 1);
  REQUIRE(Varint::encoded_size(127) == 1);
  REQUIRE(Varint::encoded_size(128) == 2);
  REQUIRE(Varint::encoded_size(16383) == 2);
  REQUIRE(Varint::encoded_size(16384) == 3);
  REQUIRE(Varint::encoded_size(0xFFFFFFFFFFFFFFFF) == 10);
}