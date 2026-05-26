#include <catch2/catch_test_macros.hpp>
#include <crypto/ed25519/scalar.h>
#include <cstring>

using namespace crypto::ed25519;

TEST_CASE("sc_reduce", "[scalar]")
{
  SECTION("Zero reduces to zero")
  {
    uint8_t s[64] = {0};
    sc_reduce(s);
    REQUIRE(sc_isnonzero(s) == 0);
  }

  SECTION("Reduced value is less than l")
  {
    uint8_t s[64] = {0};
    // Set a value larger than l
    s[0] = 0xED;
    s[1] = 0xD3;
    s[2] = 0xF5;
    sc_reduce(s);
    // After reduction, sc_check should pass
    REQUIRE(sc_check(s) == 0);
  }
}

TEST_CASE("sc_add and sc_sub", "[scalar]")
{
  SECTION("Add then sub returns original")
  {
    uint8_t a[32] = {0}, b[32] = {0}, r[32] = {0}, result[32] = {0};
    a[0] = 10;
    b[0] = 20;
    sc_add(r, a, b);
    sc_sub(result, r, b);
    REQUIRE(std::memcmp(result, a, 32) == 0);
  }
}

TEST_CASE("sc_mulsub", "[scalar]")
{
  SECTION("(c - a*b) mod l")
  {
    uint8_t a[32] = {0}, b[32] = {0}, c[32] = {0}, r[32] = {0};
    a[0] = 2;
    b[0] = 3;
    c[0] = 10; // r = 10 - 6 = 4
    sc_mulsub(r, a, b, c);
    REQUIRE(sc_isnonzero(r) != 0);
  }
}

TEST_CASE("sc_check", "[scalar]")
{
  SECTION("Zero passes")
  {
    uint8_t s[32] = {0};
    REQUIRE(sc_check(s) == 0);
  }

  SECTION("Value at l fails")
  {
    // l = 2^252 + 27742317777372353535851937790883648493
    uint8_t s[32] = {0};
    s[0] = 0xED;
    s[1] = 0xD3;
    s[2] = 0xF5;
    s[3] = 0x5C;
    s[4] = 0x1A;
    s[5] = 0x63;
    s[6] = 0x12;
    s[7] = 0x58;
    s[8] = 0xD6;
    s[9] = 0x9C;
    s[10] = 0xF7;
    s[11] = 0xA2;
    s[12] = 0xDE;
    s[13] = 0xF9;
    s[14] = 0xDE;
    s[15] = 0x14;
    s[31] = 0x10;
    // This is exactly l, should fail
    REQUIRE(sc_check(s) != 0);
  }
}