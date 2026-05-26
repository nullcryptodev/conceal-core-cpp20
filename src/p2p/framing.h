#pragma once

#include <cstdint>
#include <vector>
#include <span>
#include <optional>

namespace p2p
{

  inline constexpr uint64_t kLevinSignature = 0x0101010101012101ULL;
  inline constexpr uint32_t kLevinRequest = 0x00000001;
  inline constexpr uint32_t kLevinResponse = 0x00000002;
  inline constexpr uint32_t kLevinVersion = 1;
  inline constexpr uint32_t kLevinMaxPayload = 100 * 1024 * 1024;
  inline constexpr int32_t kLevinOk = 1;

#pragma pack(push, 1)
  struct FrameHeader
  {
    uint64_t signature;
    uint64_t payload_size;
    uint8_t has_response;
    uint32_t command;
    int32_t return_code;
    uint32_t flags;
    uint32_t protocol_version;
  };
#pragma pack(pop)

  [[nodiscard]] auto encode_frame(
      uint32_t command,
      std::span<const uint8_t> payload,
      bool is_response,
      int32_t return_code = kLevinOk)
      -> std::vector<uint8_t>;

  [[nodiscard]] auto decode_frame_header(std::span<const uint8_t> data)
      -> std::optional<std::pair<FrameHeader, size_t>>;

} // namespace p2p