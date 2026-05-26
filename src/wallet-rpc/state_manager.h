#pragma once

#include <wallet/types.h>
#include <wallet/output_scanner.h>
#include <crypto/types.h>
#include <string>
#include <vector>
#include <mutex>

namespace wallet_rpc
{

  class StateManager
  {
  public:
    explicit StateManager(const std::string &data_dir);

    auto load(
        wallet::AccountKeys &keys,
        std::vector<wallet::OwnedOutput> &outputs,
        std::vector<wallet::SentTransaction> &sent_txs,
        uint32_t &scan_height) -> bool;

    auto save(
        const wallet::AccountKeys &keys,
        const std::vector<wallet::OwnedOutput> &outputs,
        const std::vector<wallet::SentTransaction> &sent_txs,
        uint32_t scan_height) -> bool;

    auto exists() const -> bool;
    auto file_path() const -> std::string;

  private:
    std::string data_dir_;
    mutable std::mutex mutex_;

    static constexpr uint32_t kMagic = 0x43435354;
    static constexpr uint32_t kVersion = 2;
  };

} // namespace wallet_rpc