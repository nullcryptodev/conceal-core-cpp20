#include "kv_binary_output.h"
#include <cstring>
#include <stdexcept>

namespace serialization
{

  inline constexpr uint32_t kSignatureA = 0x01011101;
  inline constexpr uint32_t kSignatureB = 0x01020101;
  inline constexpr uint8_t kVersion = 1;

  inline constexpr uint8_t kTypeInt64 = 1;
  inline constexpr uint8_t kTypeInt32 = 2;
  inline constexpr uint8_t kTypeInt16 = 3;
  inline constexpr uint8_t kTypeInt8 = 4;
  inline constexpr uint8_t kTypeUint64 = 5;
  inline constexpr uint8_t kTypeUint32 = 6;
  inline constexpr uint8_t kTypeUint16 = 7;
  inline constexpr uint8_t kTypeUint8 = 8;
  inline constexpr uint8_t kTypeDouble = 9;
  inline constexpr uint8_t kTypeString = 10;
  inline constexpr uint8_t kTypeBool = 11;
  inline constexpr uint8_t kTypeObject = 12;
  inline constexpr uint8_t kTypeArray = 13;
  inline constexpr uint8_t kFlagArray = 0x80;

  inline constexpr uint8_t kSizeMarkByte = 0;
  inline constexpr uint8_t kSizeMarkWord = 1;
  inline constexpr uint8_t kSizeMarkDword = 2;
  inline constexpr uint8_t kSizeMarkInt64 = 3;

  KvBinaryOutputSerializer::KvBinaryOutputSerializer() : ISerializer(Type::OUTPUT)
  {
    level_stack_.push_back(Level(""));
    object_stack_.push_back({});
  }

  auto KvBinaryOutputSerializer::data() const -> std::vector<uint8_t>
  {
    std::vector<uint8_t> result;

    // Write signatures as explicit little-endian bytes (matches Rust put_u32_le)
    // Signature A: 0x01011101
    result.push_back(0x01);
    result.push_back(0x11);
    result.push_back(0x01);
    result.push_back(0x01);
    // Signature B: 0x01020101
    result.push_back(0x01);
    result.push_back(0x01);
    result.push_back(0x02);
    result.push_back(0x01);

    result.push_back(kVersion);

    auto size_bytes = pack_array_size(level_stack_.front().count);
    result.insert(result.end(), size_bytes.begin(), size_bytes.end());

    const auto &root_data = object_stack_.front();
    result.insert(result.end(), root_data.begin(), root_data.end());

    return result;
  }

  auto &KvBinaryOutputSerializer::current_buffer()
  {
    return object_stack_.back();
  }

  void KvBinaryOutputSerializer::begin_object()
  {
    check_array_preamble(kTypeObject);
    level_stack_.push_back(Level(""));
    object_stack_.push_back({});
  }

  void KvBinaryOutputSerializer::begin_object(const std::string &name)
  {
    check_array_preamble(kTypeObject);
    level_stack_.push_back(Level(name));
    object_stack_.push_back({});
  }

  void KvBinaryOutputSerializer::end_object()
  {
    auto level = std::move(level_stack_.back());
    level_stack_.pop_back();
    auto obj_data = std::move(object_stack_.back());
    object_stack_.pop_back();

    auto &out = current_buffer();

    if (!level.name.empty())
    {
      auto name_len = static_cast<uint8_t>(level.name.size());
      out.push_back(name_len);
      out.insert(out.end(), level.name.begin(), level.name.end());
    }
    out.push_back(kTypeObject);

    auto size_bytes = pack_array_size(level.count);
    out.insert(out.end(), size_bytes.begin(), size_bytes.end());
    out.insert(out.end(), obj_data.begin(), obj_data.end());

    if (!level_stack_.empty() && level_stack_.back().state == State::Object)
    {
      ++level_stack_.back().count;
    }
  }

  void KvBinaryOutputSerializer::begin_array(size_t &size)
  {
    level_stack_.push_back(Level("", size));
  }

  void KvBinaryOutputSerializer::begin_array(const std::string &name, size_t &size)
  {
    level_stack_.push_back(Level(name, size));
  }

  void KvBinaryOutputSerializer::end_array()
  {
    if (!level_stack_.empty() && level_stack_.back().state == State::Array)
    {
      level_stack_.pop_back();
      if (!level_stack_.empty() && level_stack_.back().state == State::Object)
      {
        ++level_stack_.back().count;
      }
    }
  }

  void KvBinaryOutputSerializer::binary(void *data, size_t size)
  {
    if (size > 0)
    {
      write_element_prefix(kTypeString);
      auto &out = current_buffer();
      auto size_bytes = pack_array_size(size);
      out.insert(out.end(), size_bytes.begin(), size_bytes.end());
      out.insert(out.end(),
                 static_cast<const uint8_t *>(data),
                 static_cast<const uint8_t *>(data) + size);
    }
  }

  void KvBinaryOutputSerializer::binary(const std::string &name, void *data, size_t size)
  {
    if (size > 0)
    {
      write_element_prefix(kTypeString, name);
      auto &out = current_buffer();
      auto size_bytes = pack_array_size(size);
      out.insert(out.end(), size_bytes.begin(), size_bytes.end());
      out.insert(out.end(),
                 static_cast<const uint8_t *>(data),
                 static_cast<const uint8_t *>(data) + size);
    }
  }

  void KvBinaryOutputSerializer::write_uint8(uint8_t value)
  {
    write_element_prefix(kTypeUint8);
    current_buffer().push_back(value);
  }

  void KvBinaryOutputSerializer::write_uint8(const std::string &name, uint8_t value)
  {
    write_element_prefix(kTypeUint8, name);
    current_buffer().push_back(value);
  }

  void KvBinaryOutputSerializer::write_uint16(uint16_t value)
  {
    write_element_prefix(kTypeUint16);
    auto &out = current_buffer();
    out.push_back(static_cast<uint8_t>(value));
    out.push_back(static_cast<uint8_t>(value >> 8));
  }

  void KvBinaryOutputSerializer::write_uint16(const std::string &name, uint16_t value)
  {
    write_element_prefix(kTypeUint16, name);
    auto &out = current_buffer();
    out.push_back(static_cast<uint8_t>(value));
    out.push_back(static_cast<uint8_t>(value >> 8));
  }

  void KvBinaryOutputSerializer::write_uint32(uint32_t value)
  {
    write_element_prefix(kTypeUint32);
    auto &out = current_buffer();
    out.push_back(static_cast<uint8_t>(value));
    out.push_back(static_cast<uint8_t>(value >> 8));
    out.push_back(static_cast<uint8_t>(value >> 16));
    out.push_back(static_cast<uint8_t>(value >> 24));
  }

  void KvBinaryOutputSerializer::write_uint32(const std::string &name, uint32_t value)
  {
    write_element_prefix(kTypeUint32, name);
    auto &out = current_buffer();
    out.push_back(static_cast<uint8_t>(value));
    out.push_back(static_cast<uint8_t>(value >> 8));
    out.push_back(static_cast<uint8_t>(value >> 16));
    out.push_back(static_cast<uint8_t>(value >> 24));
  }

  void KvBinaryOutputSerializer::write_uint64(uint64_t value)
  {
    write_element_prefix(kTypeUint64);
    auto &out = current_buffer();
    for (int i = 0; i < 8; ++i)
    {
      out.push_back(static_cast<uint8_t>(value >> (i * 8)));
    }
  }

  void KvBinaryOutputSerializer::write_uint64(const std::string &name, uint64_t value)
  {
    write_element_prefix(kTypeUint64, name);
    auto &out = current_buffer();
    for (int i = 0; i < 8; ++i)
    {
      out.push_back(static_cast<uint8_t>(value >> (i * 8)));
    }
  }

  void KvBinaryOutputSerializer::write_string(const std::string &value)
  {
    write_element_prefix(kTypeString);
    auto &out = current_buffer();
    auto size_bytes = pack_array_size(value.size());
    out.insert(out.end(), size_bytes.begin(), size_bytes.end());
    out.insert(out.end(), value.begin(), value.end());
  }

  void KvBinaryOutputSerializer::write_string(const std::string &name, const std::string &value)
  {
    write_element_prefix(kTypeString, name);
    auto &out = current_buffer();
    auto size_bytes = pack_array_size(value.size());
    out.insert(out.end(), size_bytes.begin(), size_bytes.end());
    out.insert(out.end(), value.begin(), value.end());
  }

  void KvBinaryOutputSerializer::write_element_prefix(uint8_t type)
  {
    if (level_stack_.empty())
      return;

    auto &level = level_stack_.back();
    check_array_preamble(type);

    if (level.state != State::Array)
    {
      if (!level.name.empty())
      {
        auto &out = current_buffer();
        auto name_len = static_cast<uint8_t>(level.name.size());
        out.push_back(name_len);
        out.insert(out.end(), level.name.begin(), level.name.end());
      }
      current_buffer().push_back(type);
      ++level.count;
    }
  }

  void KvBinaryOutputSerializer::write_element_prefix(uint8_t type, const std::string &name)
  {
    if (level_stack_.empty())
      return;

    auto &level = level_stack_.back();
    check_array_preamble(type);

    if (level.state != State::Array)
    {
      if (!name.empty())
      {
        auto &out = current_buffer();
        auto name_len = static_cast<uint8_t>(name.size());
        out.push_back(name_len);
        out.insert(out.end(), name.begin(), name.end());
      }
      current_buffer().push_back(type);
      ++level.count;
    }
  }

  void KvBinaryOutputSerializer::check_array_preamble(uint8_t type)
  {
    if (level_stack_.empty())
      return;

    auto &level = level_stack_.back();
    if (level.state == State::ArrayPrefix)
    {
      auto &out = current_buffer();

      if (!level.name.empty())
      {
        auto name_len = static_cast<uint8_t>(level.name.size());
        out.push_back(name_len);
        out.insert(out.end(), level.name.begin(), level.name.end());
      }

      uint8_t flag = kFlagArray | type;
      out.push_back(flag);
      auto size_bytes = pack_array_size(level.count);
      out.insert(out.end(), size_bytes.begin(), size_bytes.end());
      level.state = State::Array;
    }
  }

  auto KvBinaryOutputSerializer::pack_array_size(size_t val) -> std::vector<uint8_t>
  {
    std::vector<uint8_t> result;

    if (val <= 63)
    {
      result.push_back(static_cast<uint8_t>((val << 2) | kSizeMarkByte));
    }
    else if (val <= 16383)
    {
      uint16_t v = static_cast<uint16_t>((val << 2) | kSizeMarkWord);
      result.push_back(static_cast<uint8_t>(v));
      result.push_back(static_cast<uint8_t>(v >> 8));
    }
    else if (val <= 1073741823)
    {
      uint32_t v = static_cast<uint32_t>((val << 2) | kSizeMarkDword);
      for (int i = 0; i < 4; ++i)
      {
        result.push_back(static_cast<uint8_t>(v >> (i * 8)));
      }
    }
    else
    {
      uint64_t v = (val << 2) | kSizeMarkInt64;
      for (int i = 0; i < 8; ++i)
      {
        result.push_back(static_cast<uint8_t>(v >> (i * 8)));
      }
    }

    return result;
  }

  void KvBinaryOutputSerializer::write_varint(uint64_t /*value*/)
  {
    // Not used — this serializer uses write_uint64/write_uint32 etc.
  }

  auto KvBinaryOutputSerializer::read_varint() -> uint64_t
  {
    throw SerializationError("read_varint not supported on output serializer");
  }

} // namespace serialization