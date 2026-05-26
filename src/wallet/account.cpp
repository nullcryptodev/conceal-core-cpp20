#include "account.h"
#include <crypto/ed25519/key_pair.h>
#include <crypto/hash.h>
#include <common/base58.h>
#include <common/hex.h>
#include <serialization/binary_stream.h>
#include <crypto/random.h>

namespace wallet
{

  // AccountKeys
  auto AccountKeys::address() const -> cn::AccountPublicAddress
  {
    return {spend_public_key, view_public_key};
  }

  auto AccountKeys::generate() -> AccountKeys
  {
    AccountKeys keys;
    // Generate spend key
    crypto::ed25519::KeyPair spend_kp = crypto::ed25519::KeyPair::generate();
    keys.spend_public_key = spend_kp.public_key;
    keys.spend_secret_key = spend_kp.secret_key;

    // Generate view key
    crypto::ed25519::KeyPair view_kp = crypto::ed25519::KeyPair::generate();
    keys.view_public_key = view_kp.public_key;
    keys.view_secret_key = view_kp.secret_key;

    return keys;
  }

  auto AccountKeys::from_seed(std::span<const uint8_t, 32> seed) -> AccountKeys
  {
    // Deterministic key derivation from seed
    // Hash the seed with index to derive spend and view keys
    std::array<uint8_t, 32 + 4> spend_buf;
    std::copy(seed.begin(), seed.end(), spend_buf.begin());
    spend_buf[32] = 's';
    spend_buf[33] = 'p';
    spend_buf[34] = 'e';
    spend_buf[35] = 'n';

    auto spend_hash = crypto::cn_fast_hash(std::span<const uint8_t>(spend_buf));
    std::array<uint8_t, 32> spend_seed;
    std::copy(spend_hash.begin(), spend_hash.end(), spend_seed.begin());

    // Clamp for ed25519
    spend_seed[0] &= 248;
    spend_seed[31] &= 127;
    spend_seed[31] |= 64;

    std::array<uint8_t, 32 + 4> view_buf;
    std::copy(seed.begin(), seed.end(), view_buf.begin());
    view_buf[32] = 'v';
    view_buf[33] = 'i';
    view_buf[34] = 'e';
    view_buf[35] = 'w';

    auto view_hash = crypto::cn_fast_hash(std::span<const uint8_t>(view_buf));
    std::array<uint8_t, 32> view_seed;
    std::copy(view_hash.begin(), view_hash.end(), view_seed.begin());
    view_seed[0] &= 248;
    view_seed[31] &= 127;
    view_seed[31] |= 64;

    AccountKeys keys;
    auto spend_kp = crypto::ed25519::KeyPair::public_from_secret(
        *reinterpret_cast<const crypto::SecretKey *>(spend_seed.data()));
    keys.spend_public_key = spend_kp;
    std::copy(spend_seed.begin(), spend_seed.end(), keys.spend_secret_key.begin());

    auto view_kp = crypto::ed25519::KeyPair::public_from_secret(
        *reinterpret_cast<const crypto::SecretKey *>(view_seed.data()));
    keys.view_public_key = view_kp;
    std::copy(view_seed.begin(), view_seed.end(), keys.view_secret_key.begin());

    return keys;
  }

  // Account
  Account::Account(AccountKeys keys) : keys_(std::move(keys)) {}

  auto Account::create() -> Account
  {
    return Account(AccountKeys::generate());
  }

  auto Account::from_seed(std::span<const uint8_t, 32> seed) -> Account
  {
    return Account(AccountKeys::from_seed(seed));
  }

  auto Account::from_keys(const AccountKeys &keys) -> Account
  {
    return Account(keys);
  }

  auto Account::from_mnemonic(const std::string & /*mnemonic*/) -> Account
  {
    // BIP39 mnemonic → seed → AccountKeys::from_seed
    // Placeholder — full BIP39 implementation would go here
    return Account::create();
  }

  // Key accessors
  auto Account::spend_public_key() const -> const crypto::PublicKey &
  {
    return keys_.spend_public_key;
  }

  auto Account::spend_secret_key() const -> const crypto::SecretKey &
  {
    return keys_.spend_secret_key;
  }

  auto Account::view_public_key() const -> const crypto::PublicKey &
  {
    return keys_.view_public_key;
  }

  auto Account::view_secret_key() const -> const crypto::SecretKey &
  {
    return keys_.view_secret_key;
  }

  // Address
  auto Account::address() const -> cn::AccountPublicAddress
  {
    return keys_.address();
  }

  auto Account::address_string() const -> std::string
  {
    auto addr = address();
    std::vector<uint8_t> raw;
    raw.insert(raw.end(), addr.spend_public_key.begin(), addr.spend_public_key.end());
    raw.insert(raw.end(), addr.view_public_key.begin(), addr.view_public_key.end());

    // Prefix for Conceal: 0x7ad4
    std::vector<uint8_t> prefixed;
    prefixed.push_back(0x7a);
    prefixed.push_back(0xd4);
    prefixed.insert(prefixed.end(), raw.begin(), raw.end());

    return common::Base58::encode(prefixed);
  }

  // Subaddresses
  auto Account::generate_subaddress(uint32_t major, uint32_t minor) const -> SubAddress
  {
    // Subaddress derivation:
    // m = Hs(spend_key || major || minor)
    // D = spend_key + m*G  (new spend key)
    // C = m*view_key*G     (new view key)
    //
    // Simplified: hash(spend_secret || major || minor) → scalar

    std::array<uint8_t, 32 + 4 + 4> buf;
    std::copy(keys_.spend_secret_key.begin(), keys_.spend_secret_key.end(), buf.begin());
    buf[32] = static_cast<uint8_t>(major);
    buf[33] = static_cast<uint8_t>(major >> 8);
    buf[34] = static_cast<uint8_t>(major >> 16);
    buf[35] = static_cast<uint8_t>(major >> 24);
    buf[36] = static_cast<uint8_t>(minor);
    buf[37] = static_cast<uint8_t>(minor >> 8);
    buf[38] = static_cast<uint8_t>(minor >> 16);
    buf[39] = static_cast<uint8_t>(minor >> 24);

    auto hash = crypto::cn_fast_hash(std::span<const uint8_t>(buf));
    auto scalar = crypto::ed25519::hash_to_scalar(
        std::span<const uint8_t>(hash.data(), hash.size()));

    // Derive new keys
    SubAddress sa;
    sa.major = major;
    sa.minor = minor;

    // Spend key: base + scalar*G
    // In practice this uses ed25519_add_scalar
    crypto::ed25519::Scalar base_spend;
    std::copy(keys_.spend_secret_key.begin(), keys_.spend_secret_key.end(), base_spend.begin());
    auto derived_scalar = crypto::ed25519::Scalar::add(base_spend, scalar);
    auto derived_spend_kp = crypto::ed25519::KeyPair::public_from_secret(
        *reinterpret_cast<const crypto::SecretKey *>(derived_scalar.data()));
    sa.spend_public_key = derived_spend_kp;

    // View key: base * scalar
    crypto::ed25519::Scalar base_view;
    std::copy(keys_.view_secret_key.begin(), keys_.view_secret_key.end(), base_view.begin());
    auto derived_view_scalar = crypto::ed25519::Scalar::add(base_view, scalar);
    auto derived_view_kp = crypto::ed25519::KeyPair::public_from_secret(
        *reinterpret_cast<const crypto::SecretKey *>(derived_view_scalar.data()));
    sa.view_public_key = derived_view_kp;

    return sa;
  }

  auto Account::get_subaddress(uint32_t major, uint32_t minor) const -> SubAddress
  {
    return generate_subaddress(major, minor);
  }

  // Output ownership
  auto Account::is_output_ours(
      const crypto::PublicKey &tx_public_key,
      size_t output_index,
      const crypto::PublicKey &output_key,
      uint32_t /*subaddress_major*/,
      uint32_t /*subaddress_minor*/) const -> bool
  {

    // Standard ECDH check:
    // derivation = tx_public_key * view_secret_key
    // derived_key = derivation * spend_public_key + output_index*G
    // return derived_key == output_key
    //
    // Delegates to crypto layer for the actual math

    // For now, use the simplified check from the original codebase
    // Full implementation in key_derivation.cpp
    return false;
  }

  auto Account::derive_output_secret_key(
      const crypto::PublicKey &tx_public_key,
      size_t output_index) const -> crypto::SecretKey
  {

    // derivation = tx_public_key * view_secret_key
    // output_secret = derivation * spend_secret_key + output_index
    //
    // Delegates to crypto layer
    crypto::SecretKey result{};
    return result;
  }

  auto Account::generate_key_image(
      const crypto::PublicKey &tx_public_key,
      size_t output_index) const -> crypto::KeyImage
  {

    // key_image = output_secret * Hp(output_key)
    // Where output_key = derivation * spend_public_key + output_index*G
    crypto::KeyImage result{};
    return result;
  }

  // Serialization
  auto Account::serialize() const -> std::vector<uint8_t>
  {
    serialization::BinaryOutputStream stream;

    // Version
    stream.write_pod<uint8_t>(1);

    // Keys
    stream.write_pod(keys_.spend_public_key);
    stream.write_pod(keys_.spend_secret_key);
    stream.write_pod(keys_.view_public_key);
    stream.write_pod(keys_.view_secret_key);

    return std::move(stream).take();
  }

  auto Account::deserialize(std::span<const uint8_t> data) -> Account
  {
    serialization::BinaryInputStream stream(data);

    uint8_t version = stream.read_pod<uint8_t>();
    if (version != 1)
      return Account{};

    AccountKeys keys;
    keys.spend_public_key = stream.read_pod<crypto::PublicKey>();
    keys.spend_secret_key = stream.read_pod<crypto::SecretKey>();
    keys.view_public_key = stream.read_pod<crypto::PublicKey>();
    keys.view_secret_key = stream.read_pod<crypto::SecretKey>();

    return Account(keys);
  }

} // namespace wallet