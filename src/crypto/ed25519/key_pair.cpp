#include "key_pair.h"
#include "ge_ops.h"
#include "scalar.h"
#include <crypto/hash.h>
#include <cstring>
#include <crypto/random.h>

namespace crypto::ed25519
{

  auto KeyPair::generate() -> KeyPair
  {
    KeyPair result;

    // Generate random secret key using libsodium
    auto random = crypto::rand_bytes(kSecretKeySize);
    std::copy(random.begin(), random.end(), result.secret_key.begin());

    // Clamp the secret key (standard ed25519 clamping)
    result.secret_key[0] &= 248;
    result.secret_key[31] &= 127;
    result.secret_key[31] |= 64;

    // Derive public key
    result.public_key = public_from_secret(result.secret_key);

    return result;
  }

  auto KeyPair::public_from_secret(const crypto::SecretKey &sk) -> crypto::PublicKey
  {
    // Derive the scalar from the secret key
    std::array<uint8_t, 32> scalar_copy;
    std::copy(sk.begin(), sk.end(), scalar_copy.begin());

    // Hash the secret key to get the scalar
    auto hash = crypto::cn_fast_hash(std::span<const uint8_t>(sk.data(), sk.size()));
    std::copy(hash.begin(), hash.end(), scalar_copy.begin());

    // Clamp
    scalar_copy[0] &= 248;
    scalar_copy[31] &= 127;
    scalar_copy[31] |= 64;

    // Compute public key: H = a * B
    GeP3 point;
    ge_scalarmult_base(point, scalar_copy.data());

    crypto::PublicKey result;
    ge_p3_tobytes(result.data(), point);

    return result;
  }

  auto KeyPair::check_key(const crypto::PublicKey &pk) -> bool
  {
    GeP3 point;
    return ge_frombytes_vartime(point, pk.data()) == 0;
  }

  // Scalar methods
  auto Scalar::reduce(std::span<const uint8_t, 64> input) -> Scalar
  {
    Scalar result;
    std::copy(input.begin(), input.begin() + 32, result.begin());
    sc_reduce(result.data());
    return result;
  }

  auto Scalar::add(const Scalar &a, const Scalar &b) -> Scalar
  {
    Scalar result;
    sc_add(result.data(), a.data(), b.data());
    return result;
  }

  auto Scalar::sub(const Scalar &a, const Scalar &b) -> Scalar
  {
    Scalar result;
    sc_sub(result.data(), a.data(), b.data());
    return result;
  }

  auto Scalar::mul_sub(const Scalar &a, const Scalar &b, const Scalar &c) -> Scalar
  {
    Scalar result;
    sc_mulsub(result.data(), a.data(), b.data(), c.data());
    return result;
  }

  auto Scalar::is_zero() const -> bool
  {
    return sc_isnonzero(this->data()) == 0;
  }

  // Free functions
  auto hash_to_scalar(std::span<const uint8_t> data) -> Scalar
  {
    auto hash = crypto::cn_fast_hash(data);
    Scalar result;
    std::copy(hash.begin(), hash.end(), result.begin());
    sc_reduce32(result.data());
    return result;
  }

  auto hash_to_point(const crypto::PublicKey &key) -> GeP3
  {
    GeP2 p2;
    ge_fromfe_frombytes_vartime(p2, key.data());

    GeP1P1 p1p1;
    ge_mul8(p1p1, p2);

    GeP3 result;
    ge_p1p1_to_p3(result, p1p1);
    return result;
  }

} // namespace crypto::ed25519