#pragma once

#include "binary_stream.h"
#include <vector>
#include <span>
#include <cstdint>

namespace serialization
{

  // Serialize any Serializable type to a raw positional binary blob (no KV header)
  template <Serializable T>
  auto to_raw_binary(const T &obj) -> std::vector<uint8_t>
  {
    BinaryOutputStream stream;
    KvBinarySerializer ser(ISerializer::Type::OUTPUT, stream);
    T mutable_obj = obj;
    serialize(mutable_obj, ser);
    return std::move(stream).take();
  }

  // Deserialize a raw positional binary blob to a Serializable type
  template <Serializable T>
  auto from_raw_binary(std::span<const uint8_t> data) -> T
  {
    BinaryInputStream stream(data);
    KvBinarySerializer ser(ISerializer::Type::INPUT, stream);
    T obj{};
    serialize(obj, ser);
    return obj;
  }

} // namespace serialization