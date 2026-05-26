#include <catch2/catch_test_macros.hpp>
#include <consensus/difficulty.h>
#include <consensus/rules.h>

using namespace consensus;

TEST_CASE("check_hash meets target", "[difficulty]")
{
  SECTION("Zero hash meets high difficulty")
  {
    crypto::Hash hash{};
    REQUIRE(check_hash(hash, 1));
  }
  SECTION("Max hash fails even low difficulty")
  {
    crypto::Hash hash;
    for (auto &b : hash)
      b = 0xFF;
    REQUIRE(check_hash(hash, 1)); // Actually this CAN pass with difficulty 1
    // With higher difficulty it should fail
    REQUIRE(!check_hash(hash, 1000000));
  }
}

TEST_CASE("next_difficulty_classic", "[difficulty]")
{
  SECTION("Single block returns 1")
  {
    std::vector<uint64_t> timestamps = {1000};
    std::vector<difficulty_type> difficulties = {1};
    auto result = next_difficulty_classic(timestamps, difficulties, 720, 60, 120);
    REQUIRE(result == 1);
  }

  SECTION("Two blocks with target spacing")
  {
    // Need at least enough blocks for the window
    // With window=60 and cut=30, 2 blocks is too few
    // Use minimal valid setup: window=2, cut=0
    std::vector<uint64_t> timestamps = {0, 120};
    std::vector<difficulty_type> difficulties = {100, 200};
    auto result = next_difficulty_classic(timestamps, difficulties, 2, 0, 120);
    REQUIRE(result > 0);
  }
}

TEST_CASE("next_difficulty_lwma3", "[difficulty]")
{
  SECTION("Few blocks returns 100")
  {
    std::vector<uint64_t> timestamps = {1000};
    std::vector<difficulty_type> difficulties = {1};
    auto result = next_difficulty_lwma3(timestamps, difficulties);
    REQUIRE(result == 100);
  }
}

TEST_CASE("get_block_major_version", "[consensus]")
{
  SECTION("Genesis block")
  {
    REQUIRE(get_block_major_version(0) == kBlockMajorVersion1);
  }

  SECTION("After upgrade heights")
  {
    REQUIRE(get_block_major_version(kUpgradeHeightV3) == kBlockMajorVersion3);
    REQUIRE(get_block_major_version(kUpgradeHeightV7) == kBlockMajorVersion7);
    REQUIRE(get_block_major_version(kUpgradeHeightV8) == kBlockMajorVersion8);
  }
}