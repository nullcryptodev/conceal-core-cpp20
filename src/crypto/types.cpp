#include "types.h"

namespace crypto
{

  auto Hash::from_hex(std::string_view hex) -> std::optional<Hash>
  {
    auto bytes = common::Hex::decode(hex);
    if (!bytes || bytes->size() != kHashSize)
      return std::nullopt;
    Hash result;
    std::copy(bytes->begin(), bytes->end(), result.begin());
    return result;
  }

  auto Hash::is_zero() const -> bool
  {
    for (auto byte : *this)
    {
      if (byte != 0)
        return false;
    }
    return true;
  }

} // namespace crypto