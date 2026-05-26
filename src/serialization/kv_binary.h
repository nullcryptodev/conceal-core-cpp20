#pragma once

#include "binary_stream.h"
#include <vector>
#include <span>
#include <cstdint>
#include <string_view>

namespace serialization
{

  // KVBinary container format constants
  inline constexpr uint32_t kKvSignatureA = 0x01011101;
  inline constexpr uint32_t kKvSignatureB = 0x01020101;
  inline constexpr uint8_t kKvFormatVersion = 1;

  // Serialize any Serializable type to a KVBinary blob
  template <Serializable T>
  auto to_binary(const T &obj) -> std::vector<uint8_t>
  {
    BinaryOutputStream stream;

    // Write header
    stream.write_pod(kKvSignatureA);
    stream.write_pod(kKvSignatureB);
    stream.write_pod(kKvFormatVersion);

    // Serialize the object
    KvBinarySerializer ser(ISerializer::Type::OUTPUT, stream);

    // Mutable copy for serialization
    T mutable_obj = obj;
    serialize(mutable_obj, ser);

    return std::move(stream).take();
  }

  // Deserialize a KVBinary blob to a Serializable type
  template <Serializable T>
  auto from_binary(std::span<const uint8_t> data) -> T
  {
    BinaryInputStream stream(data);

    // Verify header
    auto sig_a = stream.read_pod<uint32_t>();
    auto sig_b = stream.read_pod<uint32_t>();
    auto ver = stream.read_pod<uint8_t>();

    if (sig_a != kKvSignatureA || sig_b != kKvSignatureB)
    {
      throw SerializationError("Invalid KVBinary signature");
    }
    if (ver != kKvFormatVersion)
    {
      throw SerializationError("Unsupported KVBinary version");
    }

    // Deserialize — stream has already consumed the header
    // Create a new stream from the remaining data
    auto remaining = data.subspan(data.size() - stream.remaining());
    BinaryInputStream obj_stream(remaining);
    KvBinarySerializer ser(ISerializer::Type::INPUT, obj_stream);

    T obj{};
    serialize(obj, ser);
    return obj;
  }

  // Serialize without the KVBinary header (for hashing)
  template <Serializable T>
  auto to_binary_raw(const T &obj) -> std::vector<uint8_t>
  {
    BinaryOutputStream stream;
    KvBinarySerializer ser(ISerializer::Type::OUTPUT, stream);
    T mutable_obj = obj;
    serialize(mutable_obj, ser);
    return std::move(stream).take();
  }

} // namespace serialization