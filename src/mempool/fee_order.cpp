#include "fee_order.h"
#include <algorithm>
#include <cassert>

namespace mempool
{

  auto FeeOrder::sort_by_fee(
      std::span<const uint64_t> fees,
      std::span<const size_t> sizes)
      -> std::vector<FeeOrderedTx>
  {

    assert(fees.size() == sizes.size());

    std::vector<FeeOrderedTx> result;
    result.reserve(fees.size());

    for (size_t i = 0; i < fees.size(); ++i)
    {
      uint64_t fpbyte = (sizes[i] > 0) ? (fees[i] * 1000 / sizes[i]) : 0;
      result.push_back({i, fpbyte, fees[i], sizes[i]});
    }

    // Sort descending: highest fee-per-byte first, break ties by absolute fee
    std::sort(result.begin(), result.end(),
              [](const FeeOrderedTx &a, const FeeOrderedTx &b)
              {
                if (a.fee_per_byte != b.fee_per_byte)
                {
                  return a.fee_per_byte > b.fee_per_byte;
                }
                return a.fee > b.fee;
              });

    return result;
  }

  auto FeeOrder::fill_block_template(
      const std::vector<FeeOrderedTx> &ordered,
      size_t max_total_size)
      -> std::vector<size_t>
  {

    std::vector<size_t> selected;
    size_t total_size = 0;

    for (const auto &tx : ordered)
    {
      if (total_size + tx.size <= max_total_size)
      {
        selected.push_back(tx.index);
        total_size += tx.size;
      }
    }

    return selected;
  }

} // namespace mempool