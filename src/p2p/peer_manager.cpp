#include "peer_manager.h"
#include <serialization/binary_stream.h>
#include <algorithm>
#include <time.h>

namespace p2p
{

  PeerManager::PeerManager(bool allow_local_ip)
      : allow_local_ip_(allow_local_ip) {}

  // IP filtering
  auto PeerManager::is_ip_allowed(uint32_t ip) const -> bool
  {
    // Loopback always denied
    if ((ip & 0xFF) == 127 && ((ip >> 8) & 0xFF) == 0)
      return false;

    // Private ranges denied unless explicitly allowed
    if (!allow_local_ip_)
    {
      // 10.x.x.x
      if ((ip & 0xFF) == 10)
        return false;
      // 172.16.x.x - 172.31.x.x
      if ((ip & 0xFF) == 172 && ((ip >> 8) & 0xFF) >= 16 && ((ip >> 8) & 0xFF) <= 31)
        return false;
      // 192.168.x.x
      if ((ip & 0xFF) == 192 && ((ip >> 8) & 0xFF) == 168)
        return false;
    }

    return true;
  }

  // White list
  auto PeerManager::add_white(const PeerEntry &entry) -> bool
  {
    std::lock_guard lock(mutex_);

    if (!is_ip_allowed(entry.address.ip))
      return true; // Silently ignore

    auto it = addr_index_white_.find(entry.address);
    if (it != addr_index_white_.end())
    {
      // Update existing
      white_list_[it->second] = entry;
      // Remove from gray if present
      auto gray_it = addr_index_gray_.find(entry.address);
      if (gray_it != addr_index_gray_.end())
      {
        gray_list_.erase(gray_list_.begin() + static_cast<long>(gray_it->second));
        addr_index_gray_.erase(gray_it);
        sort_and_index();
      }
    }
    else
    {
      white_list_.push_back(entry);
    }

    sort_and_index();
    return true;
  }

  auto PeerManager::get_white(size_t index) const -> std::optional<PeerEntry>
  {
    std::lock_guard lock(mutex_);
    if (index >= white_list_.size())
      return std::nullopt;
    return white_list_[index];
  }

  auto PeerManager::white_count() const -> size_t
  {
    std::lock_guard lock(mutex_);
    return white_list_.size();
  }

  auto PeerManager::get_white_head(size_t count) const -> std::vector<PeerEntry>
  {
    std::lock_guard lock(mutex_);
    size_t n = std::min(count, white_list_.size());
    return std::vector<PeerEntry>(white_list_.begin(), white_list_.begin() + static_cast<long>(n));
  }

  auto PeerManager::get_all_white() const -> std::vector<PeerEntry>
  {
    std::lock_guard lock(mutex_);
    return white_list_;
  }

  // Gray list
  auto PeerManager::add_gray(const PeerEntry &entry) -> bool
  {
    std::lock_guard lock(mutex_);

    if (!is_ip_allowed(entry.address.ip))
      return true;

    // Don't add if already in white
    if (addr_index_white_.contains(entry.address))
      return true;

    auto it = addr_index_gray_.find(entry.address);
    if (it != addr_index_gray_.end())
    {
      gray_list_[it->second] = entry;
    }
    else
    {
      gray_list_.push_back(entry);
    }

    sort_and_index();
    return true;
  }

  auto PeerManager::get_gray(size_t index) const -> std::optional<PeerEntry>
  {
    std::lock_guard lock(mutex_);
    if (index >= gray_list_.size())
      return std::nullopt;
    return gray_list_[index];
  }

  auto PeerManager::gray_count() const -> size_t
  {
    std::lock_guard lock(mutex_);
    return gray_list_.size();
  }

  auto PeerManager::get_all_gray() const -> std::vector<PeerEntry>
  {
    std::lock_guard lock(mutex_);
    return gray_list_;
  }

  // Anchor list
  auto PeerManager::add_anchor(const NetworkAddress &addr, uint64_t peer_id) -> void
  {
    std::lock_guard lock(mutex_);
    PeerEntry entry{addr, peer_id, static_cast<uint64_t>(time(nullptr))};
    // Check if already exists
    for (auto &a : anchor_list_)
    {
      if (a.address == addr)
      {
        a = entry;
        return;
      }
    }
    anchor_list_.push_back(entry);
  }

  auto PeerManager::remove_anchor(const NetworkAddress &addr) -> void
  {
    std::lock_guard lock(mutex_);
    anchor_list_.erase(
        std::remove_if(anchor_list_.begin(), anchor_list_.end(),
                       [&addr](const PeerEntry &e)
                       { return e.address == addr; }),
        anchor_list_.end());
  }

  auto PeerManager::get_anchors() const -> std::vector<PeerEntry>
  {
    std::lock_guard lock(mutex_);
    return anchor_list_;
  }

  auto PeerManager::anchor_count() const -> size_t
  {
    std::lock_guard lock(mutex_);
    return anchor_list_.size();
  }

  // Operations
  void PeerManager::merge_peerlist(const std::vector<PeerEntry> &peers, int64_t time_delta)
  {
    for (auto peer : peers)
    {
      if (time_delta != 0 && peer.last_seen > 0)
      {
        peer.last_seen = static_cast<uint64_t>(
            static_cast<int64_t>(peer.last_seen) + time_delta);
      }
      add_gray(peer);
    }
    trim();
  }

  void PeerManager::set_peer_seen(uint64_t peer_id, const NetworkAddress &addr)
  {
    PeerEntry entry{addr, peer_id, static_cast<uint64_t>(time(nullptr))};
    add_white(entry);
  }

  void PeerManager::trim()
  {
    std::lock_guard lock(mutex_);

    // Trim white list: keep most recently seen
    while (white_list_.size() > kMaxWhite)
    {
      white_list_.pop_back();
    }

    // Trim gray list
    while (gray_list_.size() > kMaxGray)
    {
      gray_list_.pop_back();
    }

    sort_and_index();
  }

  void PeerManager::sort_and_index()
  {
    // Sort by last_seen descending (most recent first)
    auto cmp = [](const PeerEntry &a, const PeerEntry &b)
    {
      return a.last_seen > b.last_seen;
    };

    std::sort(white_list_.begin(), white_list_.end(), cmp);
    std::sort(gray_list_.begin(), gray_list_.end(), cmp);

    // Rebuild address indices
    addr_index_white_.clear();
    for (size_t i = 0; i < white_list_.size(); ++i)
    {
      addr_index_white_[white_list_[i].address] = i;
    }

    addr_index_gray_.clear();
    for (size_t i = 0; i < gray_list_.size(); ++i)
    {
      addr_index_gray_[gray_list_[i].address] = i;
    }
  }

  // Serialization
  auto PeerManager::serialize() const -> std::vector<uint8_t>
  {
    std::lock_guard lock(mutex_);

    serialization::BinaryOutputStream stream;

    // Version
    stream.write_pod<uint8_t>(2);

    // White list count + entries
    stream.write_varint(white_list_.size());
    for (const auto &peer : white_list_)
    {
      stream.write_pod(peer.address);
      stream.write_pod(peer.peer_id);
      stream.write_pod(peer.last_seen);
    }

    // Gray list count + entries
    stream.write_varint(gray_list_.size());
    for (const auto &peer : gray_list_)
    {
      stream.write_pod(peer.address);
      stream.write_pod(peer.peer_id);
      stream.write_pod(peer.last_seen);
    }

    // Anchor list count + entries
    stream.write_varint(anchor_list_.size());
    for (const auto &peer : anchor_list_)
    {
      stream.write_pod(peer.address);
      stream.write_pod(peer.peer_id);
      stream.write_pod(peer.last_seen);
    }

    return std::move(stream).take();
  }

  auto PeerManager::deserialize(std::span<const uint8_t> data) -> bool
  {
    std::lock_guard lock(mutex_);

    try
    {
      serialization::BinaryInputStream stream(data);

      uint8_t version = stream.read_pod<uint8_t>();
      if (version > 2)
        return false;

      // White list
      size_t white_count = static_cast<size_t>(stream.read_varint());
      white_list_.clear();
      white_list_.reserve(white_count);
      for (size_t i = 0; i < white_count; ++i)
      {
        PeerEntry peer;
        peer.address = stream.read_pod<NetworkAddress>();
        peer.peer_id = stream.read_pod<uint64_t>();
        peer.last_seen = stream.read_pod<uint64_t>();
        white_list_.push_back(peer);
      }

      // Gray list
      size_t gray_count = static_cast<size_t>(stream.read_varint());
      gray_list_.clear();
      gray_list_.reserve(gray_count);
      for (size_t i = 0; i < gray_count; ++i)
      {
        PeerEntry peer;
        peer.address = stream.read_pod<NetworkAddress>();
        peer.peer_id = stream.read_pod<uint64_t>();
        peer.last_seen = stream.read_pod<uint64_t>();
        gray_list_.push_back(peer);
      }

      // Anchor list
      size_t anchor_count = static_cast<size_t>(stream.read_varint());
      anchor_list_.clear();
      anchor_list_.reserve(anchor_count);
      for (size_t i = 0; i < anchor_count; ++i)
      {
        PeerEntry peer;
        peer.address = stream.read_pod<NetworkAddress>();
        peer.peer_id = stream.read_pod<uint64_t>();
        peer.last_seen = stream.read_pod<uint64_t>();
        anchor_list_.push_back(peer);
      }

      sort_and_index();
      return true;
    }
    catch (...)
    {
      return false;
    }
  }

} // namespace p2p