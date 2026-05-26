#pragma once

#include "binary_stream.h"
#include <vector>
#include <string>
#include <stack>
#include <cstddef>

namespace serialization
{

  class KvBinaryOutputSerializer : public ISerializer
  {
  public:
    KvBinaryOutputSerializer();
    ~KvBinaryOutputSerializer() override = default;

    [[nodiscard]] auto data() const -> std::vector<uint8_t>;

    // ISerializer interface (nameless — used internally)
    void begin_object() override;
    void end_object() override;
    void begin_array(size_t &size) override;
    void end_array() override;
    void binary(void *data, size_t size) override;
    void write_varint(uint64_t value) override;
    auto read_varint() -> uint64_t override;

    // Nameless write methods
    void write_uint8(uint8_t value);
    void write_uint16(uint16_t value);
    void write_uint32(uint32_t value);
    void write_uint64(uint64_t value);
    void write_string(const std::string &value);

    // Named versions — pass name directly, do not mutate level state
    void begin_object(const std::string &name);
    void begin_array(const std::string &name, size_t &size);
    void write_uint8(const std::string &name, uint8_t value);
    void write_uint16(const std::string &name, uint16_t value);
    void write_uint32(const std::string &name, uint32_t value);
    void write_uint64(const std::string &name, uint64_t value);
    void write_string(const std::string &name, const std::string &value);
    void binary(const std::string &name, void *data, size_t size);

  private:
    enum class State
    {
      Root,
      Object,
      ArrayPrefix,
      Array
    };

    struct Level
    {
      State state;
      std::string name;
      size_t count = 0;

      explicit Level(std::string nm = "") : state(State::Object), name(std::move(nm)) {}
      Level(std::string nm, size_t array_size)
          : state(State::ArrayPrefix), name(std::move(nm)), count(array_size) {}
    };

    std::vector<std::vector<uint8_t>> object_stack_;
    std::vector<Level> level_stack_;

    [[nodiscard]] auto &current_buffer();
    void write_element_prefix(uint8_t type);
    void write_element_prefix(uint8_t type, const std::string &name);
    void check_array_preamble(uint8_t type);
    static auto pack_array_size(size_t val) -> std::vector<uint8_t>;
  };

} // namespace serialization