#include "checkpoint.h"
#include "rules.h"
#include <common/hex.h>
#include <fstream>
#include <sstream>
#include <algorithm>

namespace consensus
{

  // Adding
  auto CheckpointManager::add_checkpoint(
      uint32_t height, const crypto::Hash &hash) -> bool
  {

    if (checkpoints_.contains(height))
      return false;
    checkpoints_[height] = hash;
    return true;
  }

  auto CheckpointManager::add_checkpoint(
      uint32_t height, const std::string &hash_str) -> bool
  {

    auto hash = crypto::Hash::from_hex(hash_str);
    if (!hash)
      return false;
    return add_checkpoint(height, *hash);
  }

  void CheckpointManager::load_builtins(bool /*testnet*/)
  {
    // Built-in checkpoints would be loaded from a compiled-in list
    // For now, the caller populates via add_checkpoint
  }

  auto CheckpointManager::load_from_file(const std::string &path) -> bool
  {
    std::ifstream file(path);
    if (!file)
      return false;

    std::string line;
    size_t loaded = 0;

    while (std::getline(file, line))
    {
      // Format: height,hash
      auto comma = line.find(',');
      if (comma == std::string::npos)
        continue;

      std::string height_str = line.substr(0, comma);
      std::string hash_str = line.substr(comma + 1);

      // Trim whitespace
      height_str.erase(0, height_str.find_first_not_of(" \t"));
      height_str.erase(height_str.find_last_not_of(" \t") + 1);
      hash_str.erase(0, hash_str.find_first_not_of(" \t\r\n"));
      hash_str.erase(hash_str.find_last_not_of(" \t\r\n") + 1);

      uint32_t height;
      try
      {
        height = std::stoul(height_str);
      }
      catch (...)
      {
        continue;
      }

      if (add_checkpoint(height, hash_str))
        ++loaded;
    }

    return loaded > 0;
  }

  // Querying
  auto CheckpointManager::is_in_checkpoint_zone(uint32_t height) const -> bool
  {
    if (checkpoints_.empty())
      return false;
    return height <= checkpoints_.rbegin()->first;
  }

  auto CheckpointManager::check_block(
      uint32_t height, const crypto::Hash &hash) const -> bool
  {

    bool ignored;
    return check_block(height, hash, ignored);
  }

  auto CheckpointManager::check_block(
      uint32_t height, const crypto::Hash &hash,
      bool &is_checkpoint) const -> bool
  {

    auto it = checkpoints_.find(height);
    is_checkpoint = (it != checkpoints_.end());

    if (!is_checkpoint)
      return true;
    return it->second == hash;
  }

  auto CheckpointManager::is_alt_block_allowed(
      uint32_t chain_height, uint32_t block_height) const -> bool
  {

    if (block_height == 0)
      return false;

    // Don't allow reorgs deeper than the mined money unlock window
    uint32_t lowest = chain_height > kMinedMoneyUnlockWindow
                          ? chain_height - kMinedMoneyUnlockWindow
                          : 0;

    if (block_height < lowest && !is_in_checkpoint_zone(block_height))
    {
      return false;
    }

    // Within checkpoint zone, allow only if block is above the checkpoint
    auto it = checkpoints_.upper_bound(chain_height);
    if (it == checkpoints_.begin())
      return true;
    --it;
    return it->first < block_height;
  }

  // Access
  auto CheckpointManager::get_heights() const -> std::vector<uint32_t>
  {
    std::vector<uint32_t> heights;
    heights.reserve(checkpoints_.size());
    for (const auto &[height, _] : checkpoints_)
    {
      heights.push_back(height);
    }
    return heights;
  }

  auto CheckpointManager::max_height() const -> uint32_t
  {
    if (checkpoints_.empty())
      return 0;
    return checkpoints_.rbegin()->first;
  }

  auto CheckpointManager::get_checkpoints() const
      -> const std::map<uint32_t, crypto::Hash> &
  {
    return checkpoints_;
  }

  auto CheckpointManager::save_to_file(const std::string &path) const -> bool
  {
    std::ofstream file(path);
    if (!file)
      return false;

    for (const auto &[height, hash] : checkpoints_)
    {
      file << height << "," << hash.to_hex() << "\n";
    }

    return true;
  }

} // namespace consensus