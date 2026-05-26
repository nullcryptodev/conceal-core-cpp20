#include "binary_stream.h"
#include <common/varint.h>
#include <cstring>
#include <algorithm>

namespace serialization
{

  // BinaryOutputStream
  void BinaryOutputStream::write(std::span<const uint8_t> data)
  {
    buffer_.insert(buffer_.end(), data.begin(), data.end());
  }

  void BinaryOutputStream::write_varint(uint64_t value)
  {
    auto encoded = common::Varint::encode(value);
    buffer_.insert(buffer_.end(), encoded.begin(), encoded.end());
  }

  // BinaryInputStream
  BinaryInputStream::BinaryInputStream(std::span<const uint8_t> data)
      : data_(data), position_(0) {}

  void BinaryInputStream::read(std::span<uint8_t> out)
  {
    if (position_ + out.size() > data_.size())
    {
      throw SerializationError("BinaryInputStream: read past end of buffer");
    }
    std::memcpy(out.data(), data_.data() + position_, out.size());
    position_ += out.size();
  }

  auto BinaryInputStream::read_varint() -> uint64_t
  {
    auto remaining = data_.subspan(position_);
    auto result = common::Varint::decode(remaining);
    if (!result)
    {
      throw SerializationError("BinaryInputStream: invalid varint");
    }
    position_ += result->second;
    return result->first;
  }

  // KvBinarySerializer
  KvBinarySerializer::KvBinarySerializer(Type type, BinaryOutputStream &out)
      : ISerializer(type), out_(&out) {}

  KvBinarySerializer::KvBinarySerializer(Type type, BinaryInputStream &in)
      : ISerializer(type), in_(&in) {}

  void KvBinarySerializer::binary(void *data, size_t size)
  {
    if (is_output())
    {
      out_->write(std::span<const uint8_t>(
          static_cast<const uint8_t *>(data), size));
    }
    else
    {
      in_->read(std::span<uint8_t>(
          static_cast<uint8_t *>(data), size));
    }
  }

  void KvBinarySerializer::write_varint(uint64_t value)
  {
    if (is_output())
    {
      out_->write_varint(value);
    }
  }

  auto KvBinarySerializer::read_varint() -> uint64_t
  {
    if (is_input())
    {
      return in_->read_varint();
    }
    throw SerializationError("Cannot read varint on output serializer");
  }

  void KvBinarySerializer::begin_object()
  {
    // KVBinary objects are implicit — the type tag + size handle it
  }

  void KvBinarySerializer::end_object()
  {
    // No-op
  }

  void KvBinarySerializer::begin_array(size_t &size)
  {
    if (is_output())
    {
      out_->write_varint(size);
    }
    else
    {
      size = in_->read_varint();
    }
  }

  void KvBinarySerializer::end_array()
  {
    // No-op
  }

  // Convenience functions
  void serialize_varint(uint64_t &value, ISerializer &s)
  {
    if (s.is_output())
    {
      s.write_varint(value);
    }
    else
    {
      value = s.read_varint();
    }
  }

  void serialize_varint_vector(std::vector<uint32_t> &vec, ISerializer &s)
  {
    size_t size = vec.size();
    s.begin_array(size);

    if (s.is_input())
    {
      vec.resize(size);
    }

    for (size_t i = 0; i < size; ++i)
    {
      uint64_t val = vec[i];
      serialize_varint(val, s);
      if (s.is_input())
      {
        vec[i] = static_cast<uint32_t>(val);
      }
    }

    s.end_array();
  }

  void serialize_string(std::string &str, ISerializer &s)
  {
    size_t len = str.size();
    s.begin_array(len);
    if (s.is_input())
    {
      str.resize(len);
    }
    if (len > 0)
    {
      s.binary(str.data(), len);
    }
    s.end_array();
  }

  void serialize_bytes(std::vector<uint8_t> &data, ISerializer &s)
  {
    size_t len = data.size();
    s.begin_array(len);
    if (s.is_input())
    {
      data.resize(len);
    }
    if (len > 0)
    {
      s.binary(data.data(), len);
    }
    s.end_array();
  }

} // namespace serialization