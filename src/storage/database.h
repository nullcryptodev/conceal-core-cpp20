#pragma once

#include <mdbx.h>
#include <string>
#include <memory>
#include <mutex>
#include <span>
#include <cstdint>
#include <common/result.h>

namespace storage
{

  // Forward declarations
  class Database;
  class Transaction;

  // Column (database) identifiers
  enum class Column : unsigned
  {
    BlockEntries = 0,  // serialized blocks
    BlockHeaders = 1,  // BlockHeaderPOD structs
    Heights = 2,       // height → block hash
    PoolState = 3,     // mempool persistence
    FilterRecords = 4, // block filter records
    Count = 5
  };

  // Thin MDBX value wrapper
  struct Value
  {
    const void *data = nullptr;
    size_t size = 0;

    [[nodiscard]] auto as_span() const -> std::span<const uint8_t>
    {
      return {static_cast<const uint8_t *>(data), size};
    }

    [[nodiscard]] auto is_empty() const -> bool { return size == 0; }

    // Construct from raw pointer + size
    static auto from(std::span<const uint8_t> data) -> Value
    {
      return {data.data(), data.size()};
    }

    // Construct from a trivially-copyable type
    template <typename T>
    static auto from_pod(const T &pod) -> Value
    {
      return {&pod, sizeof(T)};
    }
  };

  // Database configuration
  struct DatabaseConfig
  {
    std::string data_dir;
    size_t initial_size_mb = 256; // initial mmap size
    size_t max_size_gb = 128;     // maximum mmap size (0 = unlimited)
    bool read_only = false;
  };

  // Main database class
  class Database
  {
  public:
    explicit Database(const DatabaseConfig &config);
    ~Database();

    // Non-copyable, movable
    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;
    Database(Database &&) noexcept;
    Database &operator=(Database &&) noexcept;

    // Transaction management
    [[nodiscard]] auto begin_read_txn() -> Transaction;
    [[nodiscard]] auto begin_write_txn() -> Transaction;

    // Quick single operations (create their own txn)
    [[nodiscard]] auto get(Column col, std::span<const uint8_t> key) const
        -> common::Result<Value>;

    auto put(Column col, std::span<const uint8_t> key, std::span<const uint8_t> value)
        -> common::Result<void>;

    auto remove(Column col, std::span<const uint8_t> key)
        -> common::Result<void>;

    // Info
    [[nodiscard]] auto entry_count(Column col) const -> size_t;
    [[nodiscard]] auto stats() const -> std::string;

    // Raw access for tools
    [[nodiscard]] auto raw_env() const -> MDBX_env * { return env_; }
    [[nodiscard]] auto raw_dbi(Column col) const -> MDBX_dbi { return handles_[static_cast<size_t>(col)]; }

  private:
    friend class Transaction;

    void open();
    void close();

    MDBX_env *env_ = nullptr;
    std::array<MDBX_dbi, static_cast<size_t>(Column::Count)> handles_{};
    DatabaseConfig config_;
    mutable std::mutex mutex_;
  };

  // RAII Transaction
  class Transaction
  {
  public:
    Transaction(Database &db, bool read_only);
    ~Transaction();

    // Non-copyable, movable
    Transaction(const Transaction &) = delete;
    Transaction &operator=(const Transaction &) = delete;
    Transaction(Transaction &&other) noexcept;
    Transaction &operator=(Transaction &&other) noexcept;

    // Operations
    [[nodiscard]] auto get(Column col, std::span<const uint8_t> key) -> common::Result<Value>;
    auto put(Column col, std::span<const uint8_t> key, std::span<const uint8_t> value) -> common::Result<void>;
    auto remove(Column col, std::span<const uint8_t> key) -> common::Result<void>;

    // Cursor iteration
    class Cursor
    {
    public:
      Cursor(Transaction &txn, Column col);
      ~Cursor();

      Cursor(const Cursor &) = delete;
      Cursor &operator=(const Cursor &) = delete;

      // Seek to first entry ≥ key. Returns false if none found.
      [[nodiscard]] auto seek(std::span<const uint8_t> key) -> bool;

      // Move to next entry. Returns false at end.
      [[nodiscard]] auto next() -> bool;

      // Current key/value
      [[nodiscard]] auto key() const -> Value;
      [[nodiscard]] auto value() const -> Value;

    private:
      MDBX_cursor *cursor_ = nullptr;
      MDBX_val current_key_{};
      MDBX_val current_val_{};
      bool positioned_ = false;
    };

    // Open a cursor on a column
    [[nodiscard]] auto cursor(Column col) -> Cursor;

    // Commit/abort
    void commit();
    void abort();

    [[nodiscard]] auto is_read_only() const -> bool { return read_only_; }
    [[nodiscard]] auto raw_txn() const -> MDBX_txn * { return txn_; }

  private:
    Database &db_;
    MDBX_txn *txn_ = nullptr;
    bool read_only_ = true;
    bool finished_ = false;
  };

} // namespace storage