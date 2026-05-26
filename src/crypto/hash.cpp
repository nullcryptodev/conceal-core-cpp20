#include "hash.h"
#include "pow/keccak.h"
#include "pow/aux_hashes.h"
#include <cstring>

namespace crypto
{

  auto cn_fast_hash(std::span<const uint8_t> data) -> Hash
  {
    Hash result;
    cn_fast_hash(data, result);
    return result;
  }

  void cn_fast_hash(std::span<const uint8_t> data, Hash &out)
  {
    // Use the keccak1600 function from our keccak implementation
    // It writes 200 bytes of state, we take the first 32
    uint8_t state[200];
    crypto::pow::keccak1600(data.data(), data.size(), state);
    std::memcpy(out.data(), state, 32);
  }

  auto tree_hash(std::span<const Hash> hashes) -> Hash
  {
    if (hashes.empty())
    {
      return Hash{};
    }
    if (hashes.size() == 1)
    {
      return hashes[0];
    }

    size_t count = hashes.size();
    std::vector<Hash> current(hashes.begin(), hashes.end());

    while (count > 1)
    {
      size_t pairs = count / 2;
      for (size_t i = 0; i < pairs; ++i)
      {
        std::vector<uint8_t> buffer;
        buffer.reserve(kHashSize * 2);
        buffer.insert(buffer.end(), current[2 * i].begin(), current[2 * i].end());
        buffer.insert(buffer.end(), current[2 * i + 1].begin(), current[2 * i + 1].end());
        current[i] = cn_fast_hash(buffer);
      }
      if (count % 2 != 0)
      {
        current[pairs] = current[count - 1];
        count = pairs + 1;
      }
      else
      {
        count = pairs;
      }
    }

    return current[0];
  }

  void final_hash(const uint8_t keccak_state[200], uint8_t output[32])
  {
    switch (keccak_state[0] & 3)
    {
    case 0:
      crypto::pow::blake256_hash(keccak_state, output);
      break;
    case 1:
      crypto::pow::groestl_hash(keccak_state, output);
      break;
    case 2:
      crypto::pow::jh_hash(keccak_state, output);
      break;
    case 3:
      crypto::pow::skein_hash(keccak_state, output);
      break;
    }
  }

} // namespace crypto