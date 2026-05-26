#include <catch2/catch_test_macros.hpp>
#include <crypto/ed25519/key_pair.h>
#include <crypto/ed25519/ge_ops.h>
#include <crypto/ed25519/scalar.h>

using namespace crypto::ed25519;

TEST_CASE("Key generation", "[ed25519]")
{
  SECTION("Generate produces valid keys")
  {
    auto kp = KeyPair::generate();
    REQUIRE(!kp.public_key.to_hex().empty());
    REQUIRE(KeyPair::check_key(kp.public_key));
  }

  SECTION("Public from secret is deterministic")
  {
    auto kp = KeyPair::generate();
    auto derived = KeyPair::public_from_secret(kp.secret_key);
    REQUIRE(derived == kp.public_key);
  }

  SECTION("Different keys produce different public keys")
  {
    auto kp1 = KeyPair::generate();
    auto kp2 = KeyPair::generate();
    REQUIRE(kp1.public_key != kp2.public_key);
    REQUIRE(kp1.secret_key != kp2.secret_key);
  }
}

TEST_CASE("Scalar operations", "[ed25519]")
{
  SECTION("Zero scalar is zero")
  {
    Scalar z{};
    REQUIRE(z.is_zero());
  }

  SECTION("Add and sub")
  {
    Scalar a{}, b{};
    a[0] = 1;
    b[0] = 2;
    auto sum = Scalar::add(a, b);
    auto diff = Scalar::sub(sum, b);
    REQUIRE(diff == a);
  }

  SECTION("hash_to_scalar produces valid scalar")
  {
    std::string data = "test data for scalar";
    auto scalar = hash_to_scalar(std::span<const uint8_t>(
        reinterpret_cast<const uint8_t *>(data.data()), data.size()));
    REQUIRE(!scalar.is_zero());
  }
}

TEST_CASE("Point operations", "[ed25519]")
{
  SECTION("Basepoint round-trip")
  {
    // Use the ed25519 basepoint (known valid)
    uint8_t scalar[32] = {0};
    scalar[0] = 1; // Multiply basepoint by 1 = basepoint itself
    GeP3 point;
    ge_scalarmult_base(point, scalar);

    uint8_t encoded[32];
    ge_p3_tobytes(encoded, point);

    // Re-read and verify
    GeP3 restored;
    int result = ge_frombytes_vartime(restored, encoded);
    REQUIRE(result == 0);

    uint8_t encoded2[32];
    ge_p3_tobytes(encoded2, restored);
    REQUIRE(std::memcmp(encoded, encoded2, 32) == 0);
  }
}