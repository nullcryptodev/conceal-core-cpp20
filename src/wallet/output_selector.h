#pragma once

#include "types.h"
#include <vector>
#include <cstdint>
#include <optional>

namespace wallet
{

  // Coin selection result

  struct SelectionResult
  {
    std::vector<OwnedOutput> selected_outputs;
    uint64_t total_amount = 0;
    uint64_t fee = 0;
    uint64_t change = 0;
    bool needs_change_output = false;
  };

  // Output selector
  //
  // Selects which owned outputs to spend in a transaction.
  // Strategies: optimize for privacy, minimize fee, or minimize inputs.

  enum class SelectionStrategy
  {
    Default,         // Balance privacy and efficiency
    MinimizeFee,     // Use fewest inputs
    MaximizePrivacy, // Use more inputs, create change
    Fusion,          // Select outputs of same denomination
  };

  class OutputSelector
  {
  public:
    OutputSelector() = default;

    // Configuration
    void set_strategy(SelectionStrategy strategy) { strategy_ = strategy; }
    void set_min_mixin(size_t mixin) { min_mixin_ = mixin; }
    void set_default_mixin(size_t mixin) { default_mixin_ = mixin; }
    void set_dust_threshold(uint64_t threshold) { dust_threshold_ = threshold; }

    // Selection
    //
    // Select outputs to satisfy the target amount + fee.
    // Returns the selected outputs and calculated fee/change.
    [[nodiscard]] auto select(
        const std::vector<OwnedOutput> &available_outputs,
        uint64_t target_amount,
        uint64_t fee_per_byte = 1,
        size_t min_ring_size = 5)
        -> std::optional<SelectionResult>;

    // Fee estimation
    [[nodiscard]] auto estimate_fee(
        size_t input_count,
        size_t output_count,
        size_t ring_size,
        uint64_t fee_per_byte) const -> uint64_t;

    // Change amount validation
    [[nodiscard]] auto is_dust(uint64_t amount) const -> bool;

  private:
    SelectionStrategy strategy_ = SelectionStrategy::Default;
    size_t min_mixin_ = 5;
    size_t default_mixin_ = 5;
    uint64_t dust_threshold_ = 10; // Atomic units

    // Select using default strategy
    auto select_default(
        const std::vector<OwnedOutput> &available,
        uint64_t target) -> std::optional<SelectionResult>;

    // Select using fusion strategy (same denomination)
    auto select_fusion(
        const std::vector<OwnedOutput> &available,
        uint64_t target) -> std::optional<SelectionResult>;
  };

} // namespace wallet