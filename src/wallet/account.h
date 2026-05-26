#pragma once

#include "types.h"
#include <vector>
#include <string>
#include <span>

namespace wallet
{

  // Wallet account
  class Account
  {
  public:
    Account() = default;
    explicit Account(AccountKeys keys);

    // Creation
    static auto create() -> Account;
    static auto from_seed(std::span<const uint8_t, 32> seed) -> Account;
    static auto from_keys(const AccountKeys &keys) -> Account;
    static auto from_mnemonic(const std::string &mnemonic) -> Account;

    // Keys
    [[nodiscard]] auto keys() const -> const AccountKeys & { return keys_; }
    [[nodiscard]] auto spend_public_key() const -> const crypto::PublicKey &;
    [[nodiscard]] auto spend_secret_key() const -> const crypto::SecretKey &;
    [[nodiscard]] auto view_public_key() const -> const crypto::PublicKey &;
    [[nodiscard]] auto view_secret_key() const -> const crypto::SecretKey &;

    // Address
    [[nodiscard]] auto address() const -> cn::AccountPublicAddress;
    [[nodiscard]] auto address_string() const -> std::string;

    // Subaddresses
    [[nodiscard]] auto generate_subaddress(uint32_t major, uint32_t minor) const -> SubAddress;
    [[nodiscard]] auto get_subaddress(uint32_t major, uint32_t minor) const -> SubAddress;

    // Output ownership
    // Check if an output belongs to this account
    [[nodiscard]] auto is_output_ours(
        const crypto::PublicKey &tx_public_key,
        size_t output_index,
        const crypto::PublicKey &output_key,
        uint32_t subaddress_major = 0,
        uint32_t subaddress_minor = 0) const -> bool;

    // Derive the one-time secret key for spending an output
    [[nodiscard]] auto derive_output_secret_key(
        const crypto::PublicKey &tx_public_key,
        size_t output_index) const -> crypto::SecretKey;

    // Generate key image for an output
    [[nodiscard]] auto generate_key_image(
        const crypto::PublicKey &tx_public_key,
        size_t output_index) const -> crypto::KeyImage;

    // Serialization
    [[nodiscard]] auto serialize() const -> std::vector<uint8_t>;
    static auto deserialize(std::span<const uint8_t> data) -> Account;

  private:
    AccountKeys keys_;
    // Cache for derived subaddresses
    mutable std::vector<SubAddress> subaddress_cache_;
  };

} // namespace wallet