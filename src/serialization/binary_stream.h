#pragma once

#include <cstdint>
#include <span>
#include <vector>
#include <concepts>
#include <type_traits>
#include <stdexcept>
#include <string>
#include <cstring>

namespace serialization
{

  // Exception for serialization errors
  class SerializationError : public std::runtime_error
  {
  public:
    using std::runtime_error::runtime_error;
  };

  // Concept: any trivial type that can be memcpy'd
  template <typename T>
  concept PodType = std::is_trivially_copyable_v<T> && !std::is_pointer_v<T>;

  // Binary output stream — appends to a buffer
  class BinaryOutputStream
  {
  public:
    BinaryOutputStream() = default;

    // Write raw bytes
    void write(std::span<const uint8_t> data);

    // Write a POD type directly
    template <PodType T>
    void write_pod(const T &value)
    {
      write(std::span<const uint8_t>(
          reinterpret_cast<const uint8_t *>(&value), sizeof(T)));
    }

    // Write a uint8 tag (for variant discrimination)
    void write_tag(uint8_t tag) { write_pod(tag); }

    // Write a uint64 as varint
    void write_varint(uint64_t value);

    // Access the accumulated buffer
    [[nodiscard]] auto data() const -> std::span<const uint8_t>
    {
      return buffer_;
    }

    [[nodiscard]] auto take() && -> std::vector<uint8_t>
    {
      return std::move(buffer_);
    }

    [[nodiscard]] auto size() const -> size_t { return buffer_.size(); }

  private:
    std::vector<uint8_t> buffer_;
  };

  // Binary input stream — reads from a buffer
  class BinaryInputStream
  {
  public:
    explicit BinaryInputStream(std::span<const uint8_t> data);

    // Read raw bytes
    void read(std::span<uint8_t> out);

    // Read a POD type directly
    template <PodType T>
    auto read_pod() -> T
    {
      T value;
      read(std::span<uint8_t>(reinterpret_cast<uint8_t *>(&value), sizeof(T)));
      return value;
    }

    // Read a uint8 tag
    auto read_tag() -> uint8_t { return read_pod<uint8_t>(); }

    // Read a varint
    auto read_varint() -> uint64_t;

    // How many bytes remain
    [[nodiscard]] auto remaining() const -> size_t
    {
      return data_.size() - position_;
    }

    // Have we consumed everything?
    [[nodiscard]] auto eof() const -> bool
    {
      return position_ >= data_.size();
    }

  private:
    std::span<const uint8_t> data_;
    size_t position_ = 0;
  };

  // Serializer interface
  class ISerializer
  {
  public:
    enum class Type
    {
      INPUT,
      OUTPUT
    };

    explicit ISerializer(Type type) : type_(type) {}
    virtual ~ISerializer() = default;

    [[nodiscard]] auto type() const -> Type { return type_; }
    [[nodiscard]] auto is_input() const -> bool { return type_ == Type::INPUT; }
    [[nodiscard]] auto is_output() const -> bool { return type_ == Type::OUTPUT; }

    // Pod serialization
    virtual void binary(void *data, size_t size) = 0;

    // Varint serialization (raw encoded varint, not uint64)
    virtual void write_varint(uint64_t value) = 0;
    virtual auto read_varint() -> uint64_t = 0;

    // Named entry (most serializers ignore the name)
    virtual void begin_object() = 0;
    virtual void end_object() = 0;
    virtual void begin_array(size_t &size) = 0;
    virtual void end_array() = 0;

  protected:
    Type type_;
  };

  // KVBinary serializer
  class KvBinarySerializer : public ISerializer
  {
  public:
    KvBinarySerializer(Type type, BinaryOutputStream &out);
    KvBinarySerializer(Type type, BinaryInputStream &in);

    void binary(void *data, size_t size) override;
    void write_varint(uint64_t value) override;
    auto read_varint() -> uint64_t override;
    void begin_object() override;
    void end_object() override;
    void begin_array(size_t &size) override;
    void end_array() override;

  private:
    BinaryOutputStream *out_ = nullptr;
    BinaryInputStream *in_ = nullptr;
  };

  // Convenience serialization functions
  // Serialize a type that has a serialize(ISerializer&) method
  template <typename T>
  concept Serializable = requires(T &obj, ISerializer &s) {
    { serialize(obj, s) } -> std::same_as<void>;
  };

  // Serialize a POD type via binary()
  template <PodType T>
  void serialize_pod(T &value, ISerializer &s)
  {
    s.binary(&value, sizeof(T));
  }

  // Serialize a uint64 as a varint
  void serialize_varint(uint64_t &value, ISerializer &s);

  // Serialize a vector of varint-encoded uint32s (used for output indexes)
  void serialize_varint_vector(std::vector<uint32_t> &vec, ISerializer &s);

  // Serialize a string as length-prefixed bytes
  void serialize_string(std::string &str, ISerializer &s);

  // Serialize a vector<uint8_t> as length-prefixed bytes
  void serialize_bytes(std::vector<uint8_t> &data, ISerializer &s);

} // namespace serialization