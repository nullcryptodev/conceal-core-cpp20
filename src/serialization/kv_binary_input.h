#pragma once

#include "binary_stream.h"
#include <string>
#include <vector>
#include <cstring>
#include <stdexcept>
#include <common/varint.h>

namespace serialization
{

  inline constexpr uint32_t kKvSignatureA = 0x01011101;
  inline constexpr uint32_t kKvSignatureB = 0x01020101;
  inline constexpr uint8_t kKvVersion = 1;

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

  class KvBinaryInputSerializer
  {
  public:
    explicit KvBinaryInputSerializer(std::span<const uint8_t> data);

    // Object navigation
    void begin_object(const std::string &name);
    void end_object();

    // Array navigation
    auto begin_array(const std::string &name) -> size_t; // returns element count
    void end_array();
    void enter_array_element(size_t index); // enter Nth element of current array
    void leave_array_element();             // leave current array element

    // Read scalar values from current object by name
    auto read_uint8(const std::string &name) -> uint8_t;
    auto read_uint16(const std::string &name) -> uint16_t;
    auto read_uint32(const std::string &name) -> uint32_t;
    auto read_uint64(const std::string &name) -> uint64_t;
    auto read_string(const std::string &name) -> std::string;

    // Read binary data by name
    auto read_binary(const std::string &name) -> std::vector<uint8_t>;
    void read_binary(const std::string &name, void *out, size_t expected_size);

    // Check if a named field exists at current level
    auto has_field(const std::string &name) -> bool;

  private:
    struct ValueNode
    {
      std::string name;
      uint8_t type = 0;
      std::vector<uint8_t> raw_data;
      std::vector<ValueNode> children;
    };

    ValueNode root_;
    std::vector<ValueNode *> nav_stack_;

    auto current() -> ValueNode &;

    auto parse_section(BinaryInputStream &s) -> std::vector<ValueNode>;
    auto parse_entry(BinaryInputStream &s) -> ValueNode;
    auto parse_value(BinaryInputStream &s, uint8_t type) -> ValueNode;
    auto parse_array(BinaryInputStream &s, uint8_t item_type) -> ValueNode;
    auto read_packed_size(BinaryInputStream &s) -> size_t;
    auto find_child(ValueNode &parent, const std::string &name) -> ValueNode *;
  };

} // namespace serialization