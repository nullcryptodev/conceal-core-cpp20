#include "kv_binary_input.h"
#include <common/varint.h>
#include <cstring>
#include <stdexcept>

namespace serialization
{

  KvBinaryInputSerializer::KvBinaryInputSerializer(std::span<const uint8_t> data)
  {
    BinaryInputStream stream(data);

    auto sig_a = stream.read_pod<uint32_t>();
    auto sig_b = stream.read_pod<uint32_t>();
    auto ver = stream.read_pod<uint8_t>();

    if (sig_a != kKvSignatureA || sig_b != kKvSignatureB)
      throw SerializationError("Invalid KVBinary signature");
    if (ver != kKvVersion)
      throw SerializationError("Unsupported KVBinary version");

    root_.type = kTypeObject;
    root_.children = parse_section(stream);
    nav_stack_.push_back(&root_);
  }

  auto KvBinaryInputSerializer::current() -> ValueNode &
  {
    return *nav_stack_.back();
  }

  auto KvBinaryInputSerializer::read_packed_size(BinaryInputStream &s) -> size_t
  {
    uint8_t b = s.read_pod<uint8_t>();
    uint8_t mark = b & 0x03;
    size_t value = b;

    switch (mark)
    {
    case kSizeMarkByte:
      break;
    case kSizeMarkWord:
    {
      uint8_t lo = s.read_pod<uint8_t>();
      value = b | (static_cast<size_t>(lo) << 8);
      break;
    }
    case kSizeMarkDword:
    {
      uint8_t b1 = s.read_pod<uint8_t>();
      uint8_t b2 = s.read_pod<uint8_t>();
      uint8_t b3 = s.read_pod<uint8_t>();
      value = b | (static_cast<size_t>(b1) << 8) | (static_cast<size_t>(b2) << 16) | (static_cast<size_t>(b3) << 24);
      break;
    }
    case kSizeMarkInt64:
    {
      for (int i = 1; i < 8; ++i)
      {
        uint8_t bi = s.read_pod<uint8_t>();
        value |= (static_cast<size_t>(bi) << (i * 8));
      }
      break;
    }
    }
    return value >> 2;
  }

  auto KvBinaryInputSerializer::parse_section(BinaryInputStream &s) -> std::vector<ValueNode>
  {
    size_t count = read_packed_size(s);
    std::vector<ValueNode> children;
    children.reserve(count);
    for (size_t i = 0; i < count; ++i)
      children.push_back(parse_entry(s));
    return children;
  }

  auto KvBinaryInputSerializer::parse_entry(BinaryInputStream &s) -> ValueNode
  {
    uint8_t name_len = s.read_pod<uint8_t>();
    std::string name;
    if (name_len > 0)
    {
      name.resize(name_len);
      s.read(std::span<uint8_t>(reinterpret_cast<uint8_t *>(name.data()), name_len));
    }
    uint8_t type = s.read_pod<uint8_t>();

    ValueNode node;
    node.name = name;

    if (type & kFlagArray)
    {
      type &= ~kFlagArray;
      node = parse_array(s, type);
      node.name = name;
      return node;
    }

    node = parse_value(s, type);
    node.name = name;
    return node;
  }

  auto KvBinaryInputSerializer::parse_value(BinaryInputStream &s, uint8_t type) -> ValueNode
  {
    ValueNode node;
    node.type = type;

    switch (type)
    {
    case kTypeInt64:
    case kTypeUint64:
    {
      uint64_t val = s.read_pod<uint64_t>();
      node.raw_data.resize(8);
      std::memcpy(node.raw_data.data(), &val, 8);
      break;
    }
    case kTypeInt32:
    case kTypeUint32:
    {
      uint32_t val = s.read_pod<uint32_t>();
      node.raw_data.resize(4);
      std::memcpy(node.raw_data.data(), &val, 4);
      break;
    }
    case kTypeInt16:
    case kTypeUint16:
    {
      uint16_t val = s.read_pod<uint16_t>();
      node.raw_data.resize(2);
      std::memcpy(node.raw_data.data(), &val, 2);
      break;
    }
    case kTypeInt8:
    case kTypeUint8:
    case kTypeBool:
    {
      uint8_t val = s.read_pod<uint8_t>();
      node.raw_data.resize(1);
      node.raw_data[0] = val;
      break;
    }
    case kTypeDouble:
    {
      double val = s.read_pod<double>();
      node.raw_data.resize(8);
      std::memcpy(node.raw_data.data(), &val, 8);
      break;
    }
    case kTypeString:
    {
      size_t len = read_packed_size(s);
      node.raw_data.resize(len);
      if (len > 0)
        s.read(std::span<uint8_t>(node.raw_data.data(), len));
      break;
    }
    case kTypeObject:
    {
      node.children = parse_section(s);
      break;
    }
    default:
      throw SerializationError("Unknown KVBinary type: " + std::to_string(type));
    }
    return node;
  }

  auto KvBinaryInputSerializer::parse_array(BinaryInputStream &s, uint8_t item_type) -> ValueNode
  {
    ValueNode node;
    node.type = kTypeArray;
    size_t count = read_packed_size(s);
    for (size_t i = 0; i < count; ++i)
    {
      auto child = parse_value(s, item_type);
      child.name = "";
      node.children.push_back(std::move(child));
    }
    return node;
  }

  auto KvBinaryInputSerializer::find_child(ValueNode &parent, const std::string &name) -> ValueNode *
  {
    for (auto &child : parent.children)
      if (child.name == name)
        return &child;
    return nullptr;
  }

  void KvBinaryInputSerializer::begin_object(const std::string &name)
  {
    auto *child = find_child(current(), name);
    if (!child)
      throw SerializationError("Object not found: " + name);
    if (child->type != kTypeObject)
      throw SerializationError("Field '" + name + "' is not an object");
    nav_stack_.push_back(child);
  }

  void KvBinaryInputSerializer::end_object()
  {
    if (nav_stack_.size() <= 1)
      throw SerializationError("end_object() called at root level");
    nav_stack_.pop_back();
  }

  auto KvBinaryInputSerializer::begin_array(const std::string &name) -> size_t
  {
    auto *child = find_child(current(), name);
    if (!child)
      throw SerializationError("Array not found: " + name);
    if (child->type != kTypeArray)
      throw SerializationError("Field '" + name + "' is not an array");
    nav_stack_.push_back(child);
    return child->children.size();
  }

  void KvBinaryInputSerializer::end_array()
  {
    if (nav_stack_.size() <= 1)
      throw SerializationError("end_array() called at root level");
    nav_stack_.pop_back();
  }

  void KvBinaryInputSerializer::enter_array_element(size_t index)
  {
    if (current().type != kTypeArray)
      throw SerializationError("enter_array_element called on non-array");
    if (index >= current().children.size())
      throw SerializationError("Array index out of bounds");
    nav_stack_.push_back(&current().children[index]);
  }

  void KvBinaryInputSerializer::leave_array_element()
  {
    if (nav_stack_.size() <= 1)
      throw SerializationError("leave_array_element called at root level");
    nav_stack_.pop_back();
  }

  auto KvBinaryInputSerializer::has_field(const std::string &name) -> bool
  {
    return find_child(current(), name) != nullptr;
  }

  auto KvBinaryInputSerializer::read_uint8(const std::string &name) -> uint8_t
  {
    auto *node = find_child(current(), name);
    if (!node)
      throw SerializationError("Field not found: " + name);
    if (node->raw_data.size() < 1)
      throw SerializationError("Field too small: " + name);
    return node->raw_data[0];
  }

  auto KvBinaryInputSerializer::read_uint16(const std::string &name) -> uint16_t
  {
    auto *node = find_child(current(), name);
    if (!node)
      throw SerializationError("Field not found: " + name);
    if (node->raw_data.size() < 2)
      throw SerializationError("Field too small: " + name);
    uint16_t val;
    std::memcpy(&val, node->raw_data.data(), 2);
    return val;
  }

  auto KvBinaryInputSerializer::read_uint32(const std::string &name) -> uint32_t
  {
    auto *node = find_child(current(), name);
    if (!node)
      throw SerializationError("Field not found: " + name);
    if (node->raw_data.size() < 4)
      throw SerializationError("Field too small: " + name);
    uint32_t val;
    std::memcpy(&val, node->raw_data.data(), 4);
    return val;
  }

  auto KvBinaryInputSerializer::read_uint64(const std::string &name) -> uint64_t
  {
    auto *node = find_child(current(), name);
    if (!node)
      throw SerializationError("Field not found: " + name);
    if (node->raw_data.size() < 8)
      throw SerializationError("Field too small: " + name);
    uint64_t val;
    std::memcpy(&val, node->raw_data.data(), 8);
    return val;
  }

  auto KvBinaryInputSerializer::read_string(const std::string &name) -> std::string
  {
    auto *node = find_child(current(), name);
    if (!node)
      throw SerializationError("Field not found: " + name);
    return std::string(reinterpret_cast<const char *>(node->raw_data.data()), node->raw_data.size());
  }

  auto KvBinaryInputSerializer::read_binary(const std::string &name) -> std::vector<uint8_t>
  {
    auto *node = find_child(current(), name);
    if (!node)
      throw SerializationError("Field not found: " + name);
    return node->raw_data;
  }

  void KvBinaryInputSerializer::read_binary(const std::string &name, void *out, size_t expected_size)
  {
    auto *node = find_child(current(), name);
    if (!node)
      throw SerializationError("Field not found: " + name);
    if (node->raw_data.size() != expected_size)
      throw SerializationError("Binary size mismatch for " + name);
    std::memcpy(out, node->raw_data.data(), expected_size);
  }

} // namespace serialization