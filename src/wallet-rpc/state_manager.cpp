#include "state_manager.h"
#include <serialization/binary_stream.h>
#include <fstream>
#include <cstring>

namespace wallet_rpc
{

  StateManager::StateManager(const std::string &data_dir)
      : data_dir_(data_dir) {}

  auto StateManager::file_path() const -> std::string
  {
    return data_dir_ + "/wallet_state.bin";
  }

  auto StateManager::exists() const -> bool
  {
    std::ifstream f(file_path());
    return f.good();
  }

  // Helper: read/write a vector of bytes
  static void write_bytes(serialization::BinaryOutputStream &stream, std::span<const uint8_t> data)
  {
    stream.write_varint(data.size());
    stream.write(data);
  }

  static auto read_bytes(serialization::BinaryInputStream &stream) -> std::vector<uint8_t>
  {
    size_t len = static_cast<size_t>(stream.read_varint());
    std::vector<uint8_t> data(len);
    if (len > 0)
    {
      stream.read(std::span<uint8_t>(data.data(), len));
    }
    return data;
  }

  // Helper: read/write a crypto::Hash
  static void write_hash(serialization::BinaryOutputStream &stream, const crypto::Hash &h)
  {
    stream.write(std::span<const uint8_t>(h.data(), h.size()));
  }

  static auto read_hash(serialization::BinaryInputStream &stream) -> crypto::Hash
  {
    crypto::Hash h;
    stream.read(std::span<uint8_t>(h.data(), h.size()));
    return h;
  }

  // Helper: read/write a crypto::KeyImage
  static void write_key_image(serialization::BinaryOutputStream &stream, const crypto::KeyImage &ki)
  {
    stream.write(std::span<const uint8_t>(ki.data(), ki.size()));
  }

  static auto read_key_image(serialization::BinaryInputStream &stream) -> crypto::KeyImage
  {
    crypto::KeyImage ki;
    stream.read(std::span<uint8_t>(ki.data(), ki.size()));
    return ki;
  }

  // Helper: read/write a string
  static void write_string(serialization::BinaryOutputStream &stream, const std::string &s)
  {
    stream.write_varint(s.size());
    if (!s.empty())
    {
      stream.write(std::span<const uint8_t>(reinterpret_cast<const uint8_t *>(s.data()), s.size()));
    }
  }

  static auto read_string(serialization::BinaryInputStream &stream) -> std::string
  {
    size_t len = static_cast<size_t>(stream.read_varint());
    std::string s(len, '\0');
    if (len > 0)
    {
      stream.read(std::span<uint8_t>(reinterpret_cast<uint8_t *>(s.data()), len));
    }
    return s;
  }

  // Serialize AccountKeys
  static void write_account_keys(serialization::BinaryOutputStream &stream, const wallet::AccountKeys &keys)
  {
    stream.write(std::span<const uint8_t>(keys.spend_public_key.data(), 32));
    stream.write(std::span<const uint8_t>(keys.spend_secret_key.data(), 32));
    stream.write(std::span<const uint8_t>(keys.view_public_key.data(), 32));
    stream.write(std::span<const uint8_t>(keys.view_secret_key.data(), 32));
  }

  static auto read_account_keys(serialization::BinaryInputStream &stream) -> wallet::AccountKeys
  {
    wallet::AccountKeys keys;
    stream.read(std::span<uint8_t>(keys.spend_public_key.data(), 32));
    stream.read(std::span<uint8_t>(keys.spend_secret_key.data(), 32));
    stream.read(std::span<uint8_t>(keys.view_public_key.data(), 32));
    stream.read(std::span<uint8_t>(keys.view_secret_key.data(), 32));
    return keys;
  }

  // Serialize OwnedOutput
  static void write_owned_output(serialization::BinaryOutputStream &stream, const wallet::OwnedOutput &out)
  {
    stream.write_pod(out.global_index);
    stream.write_pod(out.block_height);
    stream.write_pod(out.amount);
    stream.write(std::span<const uint8_t>(out.output_key.data(), 32));
    write_key_image(stream, out.key_image);
    stream.write(std::span<const uint8_t>(out.secret_key.data(), 32));
    stream.write_pod(static_cast<uint8_t>(out.spent ? 1 : 0));
    stream.write_pod(static_cast<uint8_t>(out.is_deposit ? 1 : 0));
    stream.write_pod(out.term);
    stream.write_pod(out.subaddress_major);
    stream.write_pod(out.subaddress_minor);
  }

  static auto read_owned_output(serialization::BinaryInputStream &stream) -> wallet::OwnedOutput
  {
    wallet::OwnedOutput out;
    out.global_index = stream.read_pod<uint64_t>();
    out.block_height = stream.read_pod<uint32_t>();
    out.amount = stream.read_pod<uint64_t>();
    stream.read(std::span<uint8_t>(out.output_key.data(), 32));
    out.key_image = read_key_image(stream);
    stream.read(std::span<uint8_t>(out.secret_key.data(), 32));
    out.spent = stream.read_pod<uint8_t>() != 0;
    out.is_deposit = stream.read_pod<uint8_t>() != 0;
    out.term = stream.read_pod<uint32_t>();
    out.subaddress_major = stream.read_pod<uint32_t>();
    out.subaddress_minor = stream.read_pod<uint32_t>();
    return out;
  }

  // Serialize SentTransaction
  static void write_sent_tx(serialization::BinaryOutputStream &stream, const wallet::SentTransaction &tx)
  {
    write_hash(stream, tx.tx_hash);
    stream.write_pod(tx.amount_sent);
    stream.write_pod(tx.fee);
    stream.write_pod(tx.timestamp);
    stream.write_pod(tx.block_height);
    stream.write_varint(tx.spent_key_images.size());
    for (const auto &ki : tx.spent_key_images)
    {
      write_key_image(stream, ki);
    }
    stream.write_varint(tx.input_amounts.size());
    for (auto amt : tx.input_amounts)
    {
      stream.write_pod(amt);
    }
    stream.write_varint(tx.output_amounts.size());
    for (auto amt : tx.output_amounts)
    {
      stream.write_pod(amt);
    }
    write_string(stream, tx.payment_id);
    stream.write_pod(static_cast<uint8_t>(tx.is_deposit ? 1 : 0));
    stream.write_pod(static_cast<uint8_t>(tx.is_fusion ? 1 : 0));
  }

  static auto read_sent_tx(serialization::BinaryInputStream &stream) -> wallet::SentTransaction
  {
    wallet::SentTransaction tx;
    tx.tx_hash = read_hash(stream);
    tx.amount_sent = stream.read_pod<uint64_t>();
    tx.fee = stream.read_pod<uint64_t>();
    tx.timestamp = stream.read_pod<uint64_t>();
    tx.block_height = stream.read_pod<uint32_t>();
    size_t ki_count = static_cast<size_t>(stream.read_varint());
    tx.spent_key_images.resize(ki_count);
    for (auto &ki : tx.spent_key_images)
    {
      ki = read_key_image(stream);
    }
    size_t in_count = static_cast<size_t>(stream.read_varint());
    tx.input_amounts.resize(in_count);
    for (auto &amt : tx.input_amounts)
    {
      amt = stream.read_pod<uint64_t>();
    }
    size_t out_count = static_cast<size_t>(stream.read_varint());
    tx.output_amounts.resize(out_count);
    for (auto &amt : tx.output_amounts)
    {
      amt = stream.read_pod<uint64_t>();
    }
    tx.payment_id = read_string(stream);
    tx.is_deposit = stream.read_pod<uint8_t>() != 0;
    tx.is_fusion = stream.read_pod<uint8_t>() != 0;
    return tx;
  }

  // Load / Save
  auto StateManager::load(
      wallet::AccountKeys &keys,
      std::vector<wallet::OwnedOutput> &outputs,
      std::vector<wallet::SentTransaction> &sent_txs,
      uint32_t &scan_height) -> bool
  {

    std::lock_guard lock(mutex_);

    std::ifstream file(file_path(), std::ios::binary);
    if (!file)
      return false;

    std::vector<uint8_t> data(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>());
    file.close();

    try
    {
      serialization::BinaryInputStream stream(data);

      uint32_t magic = stream.read_pod<uint32_t>();
      if (magic != kMagic)
        return false;

      uint32_t version = stream.read_pod<uint32_t>();
      if (version != kVersion)
        return false;

      keys = read_account_keys(stream);
      scan_height = stream.read_pod<uint32_t>();

      size_t out_count = static_cast<size_t>(stream.read_varint());
      outputs.resize(out_count);
      for (auto &out : outputs)
      {
        out = read_owned_output(stream);
      }

      size_t tx_count = static_cast<size_t>(stream.read_varint());
      sent_txs.resize(tx_count);
      for (auto &tx : sent_txs)
      {
        tx = read_sent_tx(stream);
      }

      return true;
    }
    catch (...)
    {
      return false;
    }
  }

  auto StateManager::save(
      const wallet::AccountKeys &keys,
      const std::vector<wallet::OwnedOutput> &outputs,
      const std::vector<wallet::SentTransaction> &sent_txs,
      uint32_t scan_height) -> bool
  {

    std::lock_guard lock(mutex_);

    serialization::BinaryOutputStream stream;

    stream.write_pod(kMagic);
    stream.write_pod(kVersion);

    write_account_keys(stream, keys);
    stream.write_pod(scan_height);

    stream.write_varint(outputs.size());
    for (const auto &out : outputs)
    {
      write_owned_output(stream, out);
    }

    stream.write_varint(sent_txs.size());
    for (const auto &tx : sent_txs)
    {
      write_sent_tx(stream, tx);
    }

    auto data = std::move(stream).take();

    std::string tmp = file_path() + ".tmp";
    {
      std::ofstream file(tmp, std::ios::binary | std::ios::trunc);
      if (!file)
        return false;
      file.write(reinterpret_cast<const char *>(data.data()),
                 static_cast<long>(data.size()));
    }

    std::rename(tmp.c_str(), file_path().c_str());
    return true;
  }

} // namespace wallet_rpc