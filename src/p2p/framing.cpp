#include "framing.h"
#include <cstring>
#include <stdexcept>

namespace p2p
{

  auto encode_frame(
      uint32_t command,
      std::span<const uint8_t> payload,
      bool is_response,
      int32_t return_code)
      -> std::vector<uint8_t>
  {
    FrameHeader header{};
    header.signature = kLevinSignature;
    header.payload_size = payload.size();

    // Legacy Levin protocol:
    //   Request:  has_response = 1, flags = REQUEST
    //   Response: has_response = 0, flags = RESPONSE
    //   Notify:   has_response = 0, flags = REQUEST
    if (is_response)
    {
      header.has_response = 0;
      header.flags = kLevinResponse;
    }
    else
    {
      // For notify: has_response = 0, flags = REQUEST
      // For request: has_response = 1, flags = REQUEST
      // The caller passes return_code = 0 for notify, kLevinOk for request
      header.has_response = (return_code == kLevinOk) ? 1 : 0;
      header.flags = kLevinRequest;
    }

    header.command = command;
    header.return_code = return_code;
    header.protocol_version = kLevinVersion;

    std::vector<uint8_t> result;
    result.reserve(sizeof(header) + payload.size());

    auto *header_bytes = reinterpret_cast<const uint8_t *>(&header);
    result.insert(result.end(), header_bytes, header_bytes + sizeof(header));
    result.insert(result.end(), payload.begin(), payload.end());

    return result;
  }

  auto decode_frame_header(std::span<const uint8_t> data)
      -> std::optional<std::pair<FrameHeader, size_t>>
  {
    if (data.size() < sizeof(FrameHeader))
    {
      return std::nullopt;
    }

    FrameHeader header;
    std::memcpy(&header, data.data(), sizeof(header));

    if (header.signature != kLevinSignature)
    {
      return std::nullopt;
    }

    if (header.payload_size > kLevinMaxPayload)
    {
      return std::nullopt;
    }

    return std::make_pair(header, sizeof(FrameHeader));
  }

} // namespace p2p