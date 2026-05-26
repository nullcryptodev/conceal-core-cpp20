#pragma once

#include <crypto/types.h>
#include <map>
#include <vector>
#include <string>
#include <span>

namespace consensus
{

  struct CheckpointEntry
  {
    uint32_t height;
    crypto::Hash block_hash;
  };

  class CheckpointManager
  {
  public:
    CheckpointManager() = default;

    // Adding checkpoints
    auto add_checkpoint(uint32_t height, const crypto::Hash &hash) -> bool;
    auto add_checkpoint(uint32_t height, const std::string &hash_str) -> bool;

    // Load built-in checkpoints
    void load_builtins(bool testnet);

    // Load from comma-separated file (height,hash per line)
    auto load_from_file(const std::string &path) -> bool;

    // Querying
    // Is this height within the checkpoint zone?
    [[nodiscard]] auto is_in_checkpoint_zone(uint32_t height) const -> bool;

    // Check if a block matches the checkpoint at this height
    [[nodiscard]] auto check_block(uint32_t height, const crypto::Hash &hash) const -> bool;
    [[nodiscard]] auto check_block(uint32_t height, const crypto::Hash &hash,
                                   bool &is_checkpoint) const -> bool;

    // Is an alternative chain reorganization allowed?
    [[nodiscard]] auto is_alt_block_allowed(uint32_t chain_height,
                                            uint32_t block_height) const -> bool;

    // Get all checkpoint heights
    [[nodiscard]] auto get_heights() const -> std::vector<uint32_t>;

    // Get the highest checkpoint height
    [[nodiscard]] auto max_height() const -> uint32_t;

    // Export checkpoints for saving
    [[nodiscard]] auto get_checkpoints() const
        -> const std::map<uint32_t, crypto::Hash> &;

    // Save to file
    auto save_to_file(const std::string &path) const -> bool;

  private:
    std::map<uint32_t, crypto::Hash> checkpoints_;
  };

} // namespace consensus