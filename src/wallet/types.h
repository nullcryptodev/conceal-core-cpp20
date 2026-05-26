#pragma once

#include <crypto/types.h>
#include <serialization/transaction_types.h>
#include <functional>
#include <cstdint>
#include <vector>
#include <string>

namespace wallet
{

  // Found output (result of scanning)
  struct FoundOutput
  {
    uint32_t block_height = 0;
    crypto::Hash tx_hash;
    uint32_t output_index = 0;
    uint64_t amount = 0;
    crypto::PublicKey output_key;
    crypto::PublicKey tx_public_key;
    crypto::KeyImage key_image;
    bool spent = false;
    bool is_deposit = false;
    uint32_t term = 0;
    uint8_t view_tag = 0;
    uint16_t key_index = 0;
    std::vector<uint8_t> tx_extra;
  };

  // Account
  struct AccountKeys
  {
    crypto::PublicKey spend_public_key;
    crypto::SecretKey spend_secret_key;
    crypto::PublicKey view_public_key;
    crypto::SecretKey view_secret_key;

    [[nodiscard]] auto address() const -> cn::AccountPublicAddress;
    [[nodiscard]] static auto generate() -> AccountKeys;
    [[nodiscard]] static auto from_seed(std::span<const uint8_t, 32> seed) -> AccountKeys;
  };

  // Subaddress
  struct SubAddress
  {
    uint32_t major = 0; // account index
    uint32_t minor = 0; // subaddress index
    crypto::PublicKey spend_public_key;
    crypto::PublicKey view_public_key;

    [[nodiscard]] auto to_address() const -> cn::AccountPublicAddress;
  };

  // Owned output (tracked by wallet)
  struct OwnedOutput
  {
    uint64_t global_index = 0;
    uint32_t block_height = 0;
    uint64_t amount = 0;
    crypto::PublicKey output_key;
    crypto::KeyImage key_image;
    crypto::SecretKey secret_key; // One-time secret key for spending
    bool spent = false;
    bool is_deposit = false;
    uint32_t term = 0;
    uint32_t subaddress_major = 0;
    uint32_t subaddress_minor = 0;
  };

  // Sync state
  enum class SyncMode
  {
    Local,  // Scan MDBX directly
    Remote, // Scan via RPC
  };

  struct SyncConfig
  {
    SyncMode mode = SyncMode::Local;
    std::string data_dir;         // For local mode
    std::string rpc_url;          // For remote mode
    unsigned int num_threads = 0; // 0 = auto
    uint32_t start_height = 0;
    uint32_t end_height = 0;                             // 0 = all
    std::function<void(uint32_t, uint32_t)> on_progress; // current, total
  };

  struct SyncState
  {
    uint32_t scanned_height = 0;
    std::vector<FoundOutput> new_outputs;
  };

} // namespace wallet