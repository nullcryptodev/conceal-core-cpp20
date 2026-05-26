#include "output_selector.h"
#include <algorithm>
#include <numeric>
#include <map>

namespace wallet
{

  auto OutputSelector::estimate_fee(
      size_t input_count,
      size_t output_count,
      size_t ring_size,
      uint64_t fee_per_byte) const -> uint64_t
  {

    // Rough fee estimation based on transaction structure
    // Each input: ~32 (key image) + ring_size * 32 (keys) + ring_size * 64 (signatures)
    // Each output: ~32 (key) + 8 (amount varint)
    // Extra: ~32 (tx pub key) + overhead

    size_t input_bytes = input_count * (32 + ring_size * 32 + ring_size * 64);
    size_t output_bytes = output_count * (32 + 8);
    size_t overhead = 32 + 10; // tx pub key + varint overhead

    size_t total_bytes = input_bytes + output_bytes + overhead;
    return total_bytes * fee_per_byte;
  }

  auto OutputSelector::is_dust(uint64_t amount) const -> bool
  {
    return amount < dust_threshold_;
  }

  auto OutputSelector::select(
      const std::vector<OwnedOutput> &available_outputs,
      uint64_t target_amount,
      uint64_t fee_per_byte,
      size_t min_ring_size)
      -> std::optional<SelectionResult>
  {

    if (available_outputs.empty())
      return std::nullopt;

    // Filter out spent and deposit outputs (deposits have special handling)
    std::vector<const OwnedOutput *> spendable;
    for (const auto &out : available_outputs)
    {
      if (!out.spent && !out.is_deposit)
      {
        spendable.push_back(&out);
      }
    }

    if (spendable.empty())
      return std::nullopt;

    switch (strategy_)
    {
    case SelectionStrategy::Fusion:
      return select_fusion(available_outputs, target_amount);
    default:
      return select_default(available_outputs, target_amount);
    }
  }

  auto OutputSelector::select_default(
      const std::vector<OwnedOutput> &available,
      uint64_t target) -> std::optional<SelectionResult>
  {

    // Simple greedy selection: sort by amount ascending, pick until we hit target + fee
    std::vector<const OwnedOutput *> sorted;
    for (const auto &out : available)
    {
      if (!out.spent)
        sorted.push_back(&out);
    }

    std::sort(sorted.begin(), sorted.end(),
              [](const OwnedOutput *a, const OwnedOutput *b)
              {
                return a->amount < b->amount;
              });

    SelectionResult result;
    uint64_t collected = 0;
    size_t output_count = 2; // Assume 2 outputs (recipient + change)

    for (const auto *out : sorted)
    {
      result.selected_outputs.push_back(*out);
      collected += out->amount;

      // Estimate fee with current input count
      uint64_t estimated_fee = estimate_fee(
          result.selected_outputs.size(), output_count, default_mixin_, 1);
      uint64_t estimated_change = collected - target - estimated_fee;

      if (collected >= target + estimated_fee)
      {
        result.total_amount = collected;
        result.fee = estimated_fee;

        if (estimated_change > dust_threshold_)
        {
          result.change = estimated_change;
          result.needs_change_output = true;
        }
        else
        {
          // Change is dust — absorb into fee
          result.fee += estimated_change;
          result.change = 0;
          result.needs_change_output = false;
        }

        return result;
      }
    }

    return std::nullopt; // Not enough funds
  }

  auto OutputSelector::select_fusion(
      const std::vector<OwnedOutput> &available,
      uint64_t /*target*/) -> std::optional<SelectionResult>
  {

    // Fusion: select outputs of the same denomination
    // Group by amount
    std::map<uint64_t, std::vector<const OwnedOutput *>> by_amount;
    for (const auto &out : available)
    {
      if (!out.spent)
        by_amount[out.amount].push_back(&out);
    }

    // Find a denomination with enough outputs
    for (const auto &[amount, outputs] : by_amount)
    {
      if (outputs.size() >= 12)
      { // Fusion minimum
        SelectionResult result;
        for (size_t i = 0; i < 12; ++i)
        {
          result.selected_outputs.push_back(*outputs[i]);
        }
        result.total_amount = amount * 12;
        result.fee = 0; // Fusion transactions have special fee handling
        result.change = 0;
        return result;
      }
    }

    return std::nullopt;
  }

} // namespace wallet