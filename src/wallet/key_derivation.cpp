#include "key_derivation.h"
#include <crypto/hash.h>
#include <crypto/ed25519/key_pair.h>
#include <crypto/ed25519/ge_ops.h>
#include <cstring>
#include <common/varint.h>

namespace wallet
{

  auto generate_key_derivation(
      const crypto::PublicKey &tx_public_key,
      const crypto::SecretKey &view_secret_key)
      -> crypto::KeyDerivation
  {

    // derivation = tx_public_key * view_secret_key
    // This is an Ed25519 scalar multiplication on the curve

    crypto::KeyDerivation result{};

    // Convert public key to group element
    crypto::ed25519::GeP3 point;
    if (crypto::ed25519::ge_frombytes_vartime(point, tx_public_key.data()) != 0)
    {
      return result; // Invalid public key
    }

    // Scalar multiply
    crypto::ed25519::GeP2 result_point;
    crypto::ed25519::ge_scalarmult(result_point, view_secret_key.data(), point);

    // Serialize back to bytes
    crypto::ed25519::ge_tobytes(result.data(), result_point);

    return result;
  }

  auto derive_public_key(
      const crypto::KeyDerivation &derivation,
      size_t output_index,
      const crypto::PublicKey &spend_public_key)
      -> crypto::PublicKey
  {

    // output_key = derivation * spend_public_key + output_index * G
    // = Hs(derivation || output_index) * G + spend_public_key

    // Hash derivation with output index to get scalar
    std::array<uint8_t, sizeof(crypto::KeyDerivation) + 4> buf;
    std::memcpy(buf.data(), derivation.data(), sizeof(crypto::KeyDerivation));
    buf[sizeof(crypto::KeyDerivation)] = static_cast<uint8_t>(output_index);
    buf[sizeof(crypto::KeyDerivation) + 1] = static_cast<uint8_t>(output_index >> 8);
    buf[sizeof(crypto::KeyDerivation) + 2] = static_cast<uint8_t>(output_index >> 16);
    buf[sizeof(crypto::KeyDerivation) + 3] = static_cast<uint8_t>(output_index >> 24);

    auto scalar = crypto::ed25519::hash_to_scalar(std::span<const uint8_t>(buf));

    // scalar * G
    crypto::ed25519::GeP3 scalar_point;
    crypto::ed25519::ge_scalarmult_base(scalar_point, scalar.data());

    // Add spend_public_key
    crypto::ed25519::GeP3 spend_point;
    if (crypto::ed25519::ge_frombytes_vartime(spend_point, spend_public_key.data()) != 0)
    {
      return {}; // Invalid spend key
    }

    crypto::ed25519::GeCached spend_cached;
    crypto::ed25519::ge_p3_to_cached(spend_cached, spend_point);

    crypto::ed25519::GeP1P1 sum;
    crypto::ed25519::ge_add(sum, scalar_point, spend_cached);

    crypto::ed25519::GeP3 result;
    crypto::ed25519::ge_p1p1_to_p3(result, sum);

    crypto::PublicKey result_key;
    crypto::ed25519::ge_p3_tobytes(result_key.data(), result);

    return result_key;
  }

  auto derive_secret_key(
      const crypto::KeyDerivation &derivation,
      size_t output_index,
      const crypto::SecretKey &spend_secret_key)
      -> crypto::SecretKey
  {

    // output_secret = derivation * spend_secret_key + output_index
    // = Hs(derivation || output_index) + spend_secret_key

    std::array<uint8_t, sizeof(crypto::KeyDerivation) + 4> buf;
    std::memcpy(buf.data(), derivation.data(), sizeof(crypto::KeyDerivation));
    buf[sizeof(crypto::KeyDerivation)] = static_cast<uint8_t>(output_index);
    buf[sizeof(crypto::KeyDerivation) + 1] = static_cast<uint8_t>(output_index >> 8);
    buf[sizeof(crypto::KeyDerivation) + 2] = static_cast<uint8_t>(output_index >> 16);
    buf[sizeof(crypto::KeyDerivation) + 3] = static_cast<uint8_t>(output_index >> 24);

    auto scalar = crypto::ed25519::hash_to_scalar(std::span<const uint8_t>(buf));

    // Add to spend secret key
    crypto::ed25519::Scalar spend_scalar;
    std::copy(spend_secret_key.begin(), spend_secret_key.end(), spend_scalar.begin());

    auto result_scalar = crypto::ed25519::Scalar::add(spend_scalar, scalar);

    crypto::SecretKey result;
    std::copy(result_scalar.begin(), result_scalar.end(), result.begin());
    return result;
  }

  auto generate_key_image(
      const crypto::PublicKey &output_public_key,
      const crypto::SecretKey &output_secret_key)
      -> crypto::KeyImage
  {

    // key_image = output_secret_key * Hp(output_public_key)
    // Hp is the hash-to-point function

    auto hash_point = crypto::ed25519::hash_to_point(output_public_key);

    crypto::ed25519::GeP2 result_point;
    crypto::ed25519::ge_scalarmult(result_point, output_secret_key.data(), hash_point);

    crypto::KeyImage result;
    crypto::ed25519::ge_tobytes(result.data(), result_point);

    return result;
  }

  auto underive_public_key(
      const crypto::KeyDerivation &derivation,
      size_t output_index,
      const crypto::PublicKey &output_key)
      -> crypto::PublicKey
  {

    // Reverse of derive_public_key:
    // spend_public_key = output_key - scalar * G
    // where scalar = Hs(derivation || output_index)

    std::array<uint8_t, sizeof(crypto::KeyDerivation) + 4> buf;
    std::memcpy(buf.data(), derivation.data(), sizeof(crypto::KeyDerivation));
    buf[sizeof(crypto::KeyDerivation)] = static_cast<uint8_t>(output_index);
    buf[sizeof(crypto::KeyDerivation) + 1] = static_cast<uint8_t>(output_index >> 8);
    buf[sizeof(crypto::KeyDerivation) + 2] = static_cast<uint8_t>(output_index >> 16);
    buf[sizeof(crypto::KeyDerivation) + 3] = static_cast<uint8_t>(output_index >> 24);

    auto scalar = crypto::ed25519::hash_to_scalar(std::span<const uint8_t>(buf));

    // scalar * G
    crypto::ed25519::GeP3 scalar_point;
    crypto::ed25519::ge_scalarmult_base(scalar_point, scalar.data());

    // Negate the scalar point
    crypto::ed25519::Fe neg_y;
    crypto::ed25519::fe_neg(neg_y, scalar_point.Y);
    std::copy(neg_y.begin(), neg_y.end(), scalar_point.Y.begin());

    // Add output_key + (-scalar_point)
    crypto::ed25519::GeP3 out_point;
    if (crypto::ed25519::ge_frombytes_vartime(out_point, output_key.data()) != 0)
    {
      return {};
    }

    crypto::ed25519::GeCached scalar_cached;
    crypto::ed25519::ge_p3_to_cached(scalar_cached, scalar_point);

    crypto::ed25519::GeP1P1 sum;
    crypto::ed25519::ge_sub(sum, out_point, scalar_cached);

    crypto::ed25519::GeP3 result;
    crypto::ed25519::ge_p1p1_to_p3(result, sum);

    crypto::PublicKey result_key;
    crypto::ed25519::ge_p3_tobytes(result_key.data(), result);

    return result_key;
  }

  // View tag
  auto compute_view_tag(
      const crypto::KeyDerivation &derivation,
      size_t output_index) -> uint8_t
  {

    // view_tag = H("view_tag" || derivation || varint(output_index))[0]
    uint8_t buf[8 + sizeof(crypto::KeyDerivation) + 10] = {};
    std::memcpy(buf, "view_tag", 8);
    std::memcpy(buf + 8, derivation.data(), sizeof(crypto::KeyDerivation));

    auto varint_enc = common::Varint::encode(output_index);
    std::memcpy(buf + 8 + sizeof(crypto::KeyDerivation),
                varint_enc.data(), varint_enc.size());

    auto hash = crypto::cn_fast_hash(std::span<const uint8_t>(
        buf, 8 + sizeof(crypto::KeyDerivation) + varint_enc.size()));

    return hash[0];
  }

} // namespace wallet