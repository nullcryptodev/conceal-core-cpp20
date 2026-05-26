#include "database.h"
#include <stdexcept>
#include <cstring>
#include <sstream>
#include <iomanip>

namespace storage
{

  namespace
  {

    const char *column_names[] = {
        "block_entries",
        "block_headers",
        "heights",
        "pool_state",
        "filter_records"};

    static_assert(sizeof(column_names) / sizeof(column_names[0]) == static_cast<size_t>(Column::Count));

    auto mdbx_error_str(int rc) -> std::string
    {
      return mdbx_strerror(rc);
    }

  } // namespace

  // Database
  Database::Database(const DatabaseConfig &config)
      : config_(config)
  {
    open();
  }

  Database::~Database()
  {
    close();
  }

  Database::Database(Database &&other) noexcept
      : env_(other.env_), handles_(other.handles_), config_(std::move(other.config_))
  {
    other.env_ = nullptr;
  }

  Database &Database::operator=(Database &&other) noexcept
  {
    if (this != &other)
    {
      close();
      env_ = other.env_;
      handles_ = other.handles_;
      config_ = std::move(other.config_);
      other.env_ = nullptr;
    }
    return *this;
  }

  void Database::open()
  {
    int rc = mdbx_env_create(&env_);
    if (rc != MDBX_SUCCESS)
    {
      throw std::runtime_error("mdbx_env_create: " + mdbx_error_str(rc));
    }

    mdbx_env_set_maxdbs(env_, static_cast<MDBX_dbi>(Column::Count));

    // Use MDBX_NOTLS to avoid thread-local reader slot issues
    unsigned flags = MDBX_NOSUBDIR | MDBX_LIFORECLAIM;
    if (config_.read_only)
    {
      flags |= MDBX_RDONLY;
    }

    rc = mdbx_env_open(env_, config_.data_dir.c_str(), static_cast<MDBX_env_flags_t>(flags), 0664);
    if (rc != MDBX_SUCCESS)
    {
      mdbx_env_close(env_);
      env_ = nullptr;
      throw std::runtime_error("mdbx_env_open: " + mdbx_error_str(rc));
    }

    // Open databases using raw MDBX transaction
    MDBX_txn *txn = nullptr;
    rc = mdbx_txn_begin(env_, nullptr, MDBX_TXN_READWRITE, &txn);
    if (rc != MDBX_SUCCESS)
    {
      mdbx_env_close(env_);
      env_ = nullptr;
      throw std::runtime_error("initial txn_begin: " + mdbx_error_str(rc));
    }

    for (size_t i = 0; i < static_cast<size_t>(Column::Count); ++i)
    {
      rc = mdbx_dbi_open(txn, column_names[i], MDBX_CREATE, &handles_[i]);
      if (rc != MDBX_SUCCESS)
      {
        mdbx_txn_abort(txn);
        mdbx_env_close(env_);
        env_ = nullptr;
        throw std::runtime_error("mdbx_dbi_open: " + mdbx_error_str(rc));
      }
    }

    rc = mdbx_txn_commit(txn);
    if (rc != MDBX_SUCCESS)
    {
      mdbx_env_close(env_);
      env_ = nullptr;
      throw std::runtime_error("initial txn_commit: " + mdbx_error_str(rc));
    }
  }

  void Database::close()
  {
    if (env_)
    {
      mdbx_env_close(env_);
      env_ = nullptr;
    }
  }

  auto Database::begin_read_txn() -> Transaction
  {
    return Transaction(*this, true);
  }

  auto Database::begin_write_txn() -> Transaction
  {
    return Transaction(*this, false);
  }

  auto Database::get(Column col, std::span<const uint8_t> key) const -> common::Result<Value>
  {
    auto txn = const_cast<Database *>(this)->begin_read_txn();
    return txn.get(col, key);
  }

  auto Database::put(Column col, std::span<const uint8_t> key, std::span<const uint8_t> value)
      -> common::Result<void>
  {
    auto txn = begin_write_txn();
    auto result = txn.put(col, key, value);
    if (result.is_ok())
      txn.commit();
    return result;
  }

  auto Database::remove(Column col, std::span<const uint8_t> key) -> common::Result<void>
  {
    auto txn = begin_write_txn();
    auto result = txn.remove(col, key);
    if (result.is_ok())
      txn.commit();
    return result;
  }

  auto Database::entry_count(Column col) const -> size_t
  {
    auto txn = const_cast<Database *>(this)->begin_read_txn();
    MDBX_stat stat;
    if (mdbx_dbi_stat(txn.raw_txn(), handles_[static_cast<size_t>(col)], &stat, sizeof(stat)) == MDBX_SUCCESS)
    {
      return stat.ms_entries;
    }
    return 0;
  }

  auto Database::stats() const -> std::string
  {
    auto txn = const_cast<Database *>(this)->begin_read_txn();
    std::ostringstream oss;
    for (size_t i = 0; i < static_cast<size_t>(Column::Count); ++i)
    {
      MDBX_stat stat;
      if (mdbx_dbi_stat(txn.raw_txn(), handles_[i], &stat, sizeof(stat)) == MDBX_SUCCESS)
      {
        size_t data_mb = (stat.ms_leaf_pages * 4096) >> 20;
        oss << "  " << std::setw(18) << std::left << column_names[i]
            << " " << std::setw(8) << stat.ms_entries << " entries"
            << "  " << std::setw(6) << data_mb << " MB\n";
      }
    }
    return oss.str();
  }

  // Transaction
  Transaction::Transaction(Database &db, bool read_only)
      : db_(db), read_only_(read_only)
  {
    unsigned flags = read_only ? MDBX_TXN_RDONLY : MDBX_TXN_READWRITE;
    int rc = mdbx_txn_begin(db_.env_, nullptr, static_cast<MDBX_txn_flags_t>(flags), &txn_);
    if (rc != MDBX_SUCCESS)
    {
      throw std::runtime_error("txn_begin: " + mdbx_error_str(rc));
    }
  }

  Transaction::~Transaction()
  {
    if (!finished_ && txn_)
    {
      mdbx_txn_abort(txn_);
      txn_ = nullptr;
    }
  }

  Transaction::Transaction(Transaction &&other) noexcept
      : db_(other.db_), txn_(other.txn_), read_only_(other.read_only_), finished_(other.finished_)
  {
    other.txn_ = nullptr;
    other.finished_ = true;
  }

  Transaction &Transaction::operator=(Transaction &&other) noexcept
  {
    if (this != &other)
    {
      if (!finished_ && txn_)
      {
        mdbx_txn_abort(txn_);
        txn_ = nullptr;
      }
      txn_ = other.txn_;
      read_only_ = other.read_only_;
      finished_ = other.finished_;
      other.txn_ = nullptr;
      other.finished_ = true;
    }
    return *this;
  }

  auto Transaction::get(Column col, std::span<const uint8_t> key) -> common::Result<Value>
  {
    MDBX_val mkey{const_cast<uint8_t *>(key.data()), key.size()};
    MDBX_val mval{};
    int rc = mdbx_get(txn_, db_.handles_[static_cast<size_t>(col)], &mkey, &mval);
    if (rc == MDBX_SUCCESS)
    {
      return common::Result<Value>::ok(Value{mval.iov_base, mval.iov_len});
    }
    if (rc == MDBX_NOTFOUND)
    {
      return common::Result<Value>::err("key not found");
    }
    return common::Result<Value>::err(mdbx_error_str(rc));
  }

  auto Transaction::put(Column col, std::span<const uint8_t> key, std::span<const uint8_t> value)
      -> common::Result<void>
  {
    MDBX_val mkey{const_cast<uint8_t *>(key.data()), key.size()};
    MDBX_val mval{const_cast<uint8_t *>(value.data()), value.size()};
    int rc = mdbx_put(txn_, db_.handles_[static_cast<size_t>(col)], &mkey, &mval, MDBX_UPSERT);
    if (rc == MDBX_SUCCESS)
    {
      return common::Result<void>::ok();
    }
    return common::Result<void>::err(mdbx_error_str(rc));
  }

  auto Transaction::remove(Column col, std::span<const uint8_t> key) -> common::Result<void>
  {
    MDBX_val mkey{const_cast<uint8_t *>(key.data()), key.size()};
    int rc = mdbx_del(txn_, db_.handles_[static_cast<size_t>(col)], &mkey, nullptr);
    if (rc == MDBX_SUCCESS || rc == MDBX_NOTFOUND)
    {
      return common::Result<void>::ok();
    }
    return common::Result<void>::err(mdbx_error_str(rc));
  }

  void Transaction::commit()
  {
    if (finished_)
      return;
    int rc = mdbx_txn_commit(txn_);
    finished_ = true;
    txn_ = nullptr;
    if (rc != MDBX_SUCCESS)
    {
      throw std::runtime_error("txn_commit: " + mdbx_error_str(rc));
    }
  }

  void Transaction::abort()
  {
    if (finished_)
      return;
    mdbx_txn_abort(txn_);
    finished_ = true;
    txn_ = nullptr;
  }

  auto Transaction::cursor(Column col) -> Cursor
  {
    return Cursor(*this, col);
  }

  // Cursor
  Transaction::Cursor::Cursor(Transaction &txn, Column col)
  {
    int rc = mdbx_cursor_open(txn.txn_, txn.db_.handles_[static_cast<size_t>(col)], &cursor_);
    if (rc != MDBX_SUCCESS)
    {
      throw std::runtime_error("cursor_open: " + mdbx_error_str(rc));
    }
  }

  Transaction::Cursor::~Cursor()
  {
    if (cursor_)
    {
      mdbx_cursor_close(cursor_);
    }
  }

  auto Transaction::Cursor::seek(std::span<const uint8_t> key) -> bool
  {
    current_key_ = MDBX_val{const_cast<uint8_t *>(key.data()), key.size()};
    int rc = mdbx_cursor_get(cursor_, &current_key_, &current_val_, MDBX_SET_RANGE);
    positioned_ = (rc == MDBX_SUCCESS);
    return positioned_;
  }

  auto Transaction::Cursor::next() -> bool
  {
    if (!positioned_)
      return false;
    int rc = mdbx_cursor_get(cursor_, &current_key_, &current_val_, MDBX_NEXT);
    positioned_ = (rc == MDBX_SUCCESS);
    return positioned_;
  }

  auto Transaction::Cursor::key() const -> Value
  {
    if (!positioned_)
      return {};
    return {current_key_.iov_base, current_key_.iov_len};
  }

  auto Transaction::Cursor::value() const -> Value
  {
    if (!positioned_)
      return {};
    return {current_val_.iov_base, current_val_.iov_len};
  }

} // namespace storage