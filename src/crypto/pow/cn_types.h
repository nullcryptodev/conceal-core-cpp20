#pragma once

#include <cstdint>
#include <cstddef>

namespace crypto::pow
{

  // CryptoNight algorithm variants
  enum class CnVariant : uint8_t
  {
    V0,      // Original CryptoNight
    FastV8,  // Monero-style tweak
    Conceal, // Conceal variant with floating point mixing
    GPU,     // GPU-oriented variant
  };

  // Algorithm parameters
  struct CnParams
  {
    size_t memory;        // Scratchpad size (2MB for all current variants)
    uint32_t mask;        // Address mask (0x1FFFF0)
    uint32_t iterations;  // Number of main loop iterations
    bool monero_tweak;    // Whether to apply the Monero tweak
    bool conceal_variant; // Whether to use floating point mixing
  };

  // Get parameters for a given variant
  [[nodiscard]] constexpr auto get_params(CnVariant variant) -> CnParams;

  // Scratchpad context — holds the 2MB buffer
  struct CnContext
  {
    uint8_t *long_state; // 2MB scratchpad
    uint8_t *hash_state; // 200 bytes for keccak state

    CnContext();
    ~CnContext();

    CnContext(const CnContext &) = delete;
    CnContext &operator=(const CnContext &) = delete;
    CnContext(CnContext &&) noexcept;
    CnContext &operator=(CnContext &&) noexcept;
  };

} // namespace crypto::pow