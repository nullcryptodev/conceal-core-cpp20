#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <span>
#include <optional>
#include <common/hex.h>

namespace crypto
{

  // Core sizes
  inline constexpr size_t kHashSize = 32;
  inline constexpr size_t kPublicKeySize = 32;
  inline constexpr size_t kSecretKeySize = 32;
  inline constexpr size_t kKeyImageSize = 32;
  inline constexpr size_t kSignatureSize = 64;
  inline constexpr size_t kViewTagSize = 1;

  // Hash type — 32 bytes
  struct Hash : std::array<uint8_t, kHashSize>
  {
    [[nodiscard]] auto to_hex() const -> std::string
    {
      return common::Hex::encode(*this);
    }
    [[nodiscard]] static auto from_hex(std::string_view hex) -> std::optional<Hash>;
    [[nodiscard]] auto is_zero() const -> bool;
  };

  // Public key — 32 bytes
  struct PublicKey : std::array<uint8_t, kPublicKeySize>
  {
    [[nodiscard]] auto to_hex() const -> std::string
    {
      return common::Hex::encode(*this);
    }
  };

  // Secret key — 32 bytes
  struct SecretKey : std::array<uint8_t, kSecretKeySize>
  {
  };

  // Key image — 32 bytes
  struct KeyImage : std::array<uint8_t, kKeyImageSize>
  {
    [[nodiscard]] auto to_hex() const -> std::string
    {
      return common::Hex::encode(*this);
    }
  };

  // Ring signature — 64 bytes per ring member
  struct Signature
  {
    std::array<uint8_t, 32> c;
    std::array<uint8_t, 32> r;
  };

  // View tag — 1 byte for fast wallet scanning
  struct ViewTag : std::array<uint8_t, kViewTagSize>
  {
  };

  // Key derivation — 32 bytes
  struct KeyDerivation : std::array<uint8_t, 32>
  {
  };

} // namespace crypto

// std::hash specializations must be in global std namespace
namespace std
{

  template <>
  struct hash<crypto::Hash>
  {
    size_t operator()(const crypto::Hash &h) const
    {
      size_t result = 0;
      for (size_t i = 0; i < 8; ++i)
      {
        result ^= static_cast<size_t>(h[i]) << (i * 8);
      }
      return result;
    }
  };

  template <>
  struct hash<crypto::KeyImage>
  {
    size_t operator()(const crypto::KeyImage &ki) const
    {
      size_t result = 0;
      for (size_t i = 0; i < 8; ++i)
      {
        result ^= static_cast<size_t>(ki[i]) << (i * 8);
      }
      return result;
    }
  };

} // namespace std