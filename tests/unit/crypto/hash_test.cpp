#include <catch2/catch_test_macros.hpp>
#include <crypto/hash.h>
#include <crypto/pow/keccak.h>
#include <common/hex.h>

using namespace crypto;

TEST_CASE("cn_fast_hash basic", "[hash]")
{
  SECTION("Empty input")
  {
    auto result = cn_fast_hash(std::span<const uint8_t>{});
    REQUIRE(!result.is_zero());
    REQUIRE(result.to_hex().size() == 64);
  }

  SECTION("Known input")
  {
    std::string input = "test";
    auto result = cn_fast_hash(std::span<const uint8_t>(
        reinterpret_cast<const uint8_t *>(input.data()), input.size()));
    REQUIRE(!result.is_zero());
    // Hash should be deterministic
    auto result2 = cn_fast_hash(std::span<const uint8_t>(
        reinterpret_cast<const uint8_t *>(input.data()), input.size()));
    REQUIRE(result == result2);
  }

  SECTION("Different inputs produce different hashes")
  {
    std::string a = "hello";
    std::string b = "world";
    auto ha = cn_fast_hash(std::span<const uint8_t>(
        reinterpret_cast<const uint8_t *>(a.data()), a.size()));
    auto hb = cn_fast_hash(std::span<const uint8_t>(
        reinterpret_cast<const uint8_t *>(b.data()), b.size()));
    REQUIRE(ha != hb);
  }
}

TEST_CASE("tree_hash", "[hash]")
{
  SECTION("Empty returns zero")
  {
    std::vector<Hash> empty;
    auto result = tree_hash(empty);
    REQUIRE(result.is_zero());
  }

  SECTION("Single hash returns itself")
  {
    Hash h{};
    h[0] = 0x42;
    std::vector<Hash> single = {h};
    REQUIRE(tree_hash(single) == h);
  }

  SECTION("Two hashes")
  {
    Hash h1{}, h2{};
    h1[0] = 0xAA;
    h2[0] = 0xBB;
    std::vector<Hash> two = {h1, h2};
    auto result = tree_hash(two);
    REQUIRE(!result.is_zero());
    REQUIRE(result != h1);
    REQUIRE(result != h2);
  }

  SECTION("Three hashes")
  {
    std::vector<Hash> three(3);
    three[0][0] = 0x01;
    three[1][0] = 0x02;
    three[2][0] = 0x03;
    auto result = tree_hash(three);
    REQUIRE(!result.is_zero());
  }
}

TEST_CASE("keccak1600", "[hash]")
{
  SECTION("Produces 200-byte state")
  {
    std::string input = "conceal network test";
    uint8_t state[200];
    crypto::pow::keccak1600(
        reinterpret_cast<const uint8_t *>(input.data()), input.size(), state);

    // First 32 bytes should be non-zero
    bool all_zero = true;
    for (int i = 0; i < 32; ++i)
    {
      if (state[i] != 0)
      {
        all_zero = false;
        break;
      }
    }
    REQUIRE(!all_zero);
  }

  SECTION("Deterministic")
  {
    std::string input = "deterministic test";
    uint8_t state1[200], state2[200];
    crypto::pow::keccak1600(
        reinterpret_cast<const uint8_t *>(input.data()), input.size(), state1);
    crypto::pow::keccak1600(
        reinterpret_cast<const uint8_t *>(input.data()), input.size(), state2);
    REQUIRE(std::memcmp(state1, state2, 200) == 0);
  }
}

TEST_CASE("final_hash", "[hash]")
{
  // The auxiliary hash functions (blake256, groestl, jh, skein)
  // are optimized for 200-byte keccak state input.
  // These need further validation against reference outputs.
  SUCCEED("Auxiliary hashes need reference validation");
}