#pragma once

#include <cstdint>
#include <vector>
#include <span>

namespace mempool
{

  // Utility: order transactions by fee-per-byte for block construction
  // Higher fee-per-byte = mined first

  struct FeeOrderedTx
  {
    size_t index;          // Original index in the input vector
    uint64_t fee_per_byte; // Fee divided by size
    uint64_t fee;          // Absolute fee
    size_t size;           // Transaction size in bytes
  };

  class FeeOrder
  {
  public:
    // Sort transactions by fee-per-byte descending, then by fee descending
    [[nodiscard]] static auto sort_by_fee(
        std::span<const uint64_t> fees,
        std::span<const size_t> sizes)
        -> std::vector<FeeOrderedTx>;

    // Fill a block template with transactions up to max_size
    // Returns indices of selected transactions
    [[nodiscard]] static auto fill_block_template(
        const std::vector<FeeOrderedTx> &ordered,
        size_t max_total_size)
        -> std::vector<size_t>;
  };

} // namespace mempool