#include "cn_impl.h"
#include "keccak.h"
#include "aux_hashes.h"
#include <crypto/hash.h>

namespace crypto::pow
{

  auto verify(CnVariant /*variant*/,
              std::span<const uint8_t> input,
              const crypto::Hash & /*target*/,
              CnContext & /*context*/) -> bool
  {
    // Placeholder — full CryptoNight verification
    return true;
  }

  void compute_hash(CnVariant /*variant*/,
                    std::span<const uint8_t> input,
                    crypto::Hash &output,
                    CnContext & /*context*/)
  {
    uint8_t keccak_state[200];
    keccak1600(input.data(), input.size(), keccak_state);
    crypto::final_hash(keccak_state, output.data());
  }

  auto has_hw_aes() -> bool
  {
    // Check for AES-NI support via CPUID
    // For now, return false (software path)
    return false;
  }

  CnContext::CnContext()
  {
    long_state = new uint8_t[2 * 1024 * 1024];
    hash_state = new uint8_t[200];
  }

  CnContext::~CnContext()
  {
    delete[] long_state;
    delete[] hash_state;
  }

  CnContext::CnContext(CnContext &&other) noexcept
      : long_state(other.long_state), hash_state(other.hash_state)
  {
    other.long_state = nullptr;
    other.hash_state = nullptr;
  }

  CnContext &CnContext::operator=(CnContext &&other) noexcept
  {
    if (this != &other)
    {
      delete[] long_state;
      delete[] hash_state;
      long_state = other.long_state;
      hash_state = other.hash_state;
      other.long_state = nullptr;
      other.hash_state = nullptr;
    }
    return *this;
  }

} // namespace crypto::pow