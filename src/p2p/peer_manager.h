#pragma once

#include "message.h"
#include <vector>
#include <map>
#include <mutex>
#include <optional>

namespace p2p
{

  // Peer list manager
  class PeerManager
  {
  public:
    PeerManager(bool allow_local_ip = false);

    // Configuration
    void set_allow_local_ip(bool allow) { allow_local_ip_ = allow; }
    [[nodiscard]] auto is_ip_allowed(uint32_t ip) const -> bool;

    // White list (known good peers)
    auto add_white(const PeerEntry &entry) -> bool;
    auto get_white(size_t index) const -> std::optional<PeerEntry>;
    [[nodiscard]] auto white_count() const -> size_t;
    [[nodiscard]] auto get_white_head(size_t count) const -> std::vector<PeerEntry>;
    [[nodiscard]] auto get_all_white() const -> std::vector<PeerEntry>;

    // Gray list (unverified peers)
    auto add_gray(const PeerEntry &entry) -> bool;
    auto get_gray(size_t index) const -> std::optional<PeerEntry>;
    [[nodiscard]] auto gray_count() const -> size_t;
    [[nodiscard]] auto get_all_gray() const -> std::vector<PeerEntry>;

    // Anchor list (priority peers to reconnect)
    auto add_anchor(const NetworkAddress &addr, uint64_t peer_id) -> void;
    auto remove_anchor(const NetworkAddress &addr) -> void;
    [[nodiscard]] auto get_anchors() const -> std::vector<PeerEntry>;
    [[nodiscard]] auto anchor_count() const -> size_t;

    // Operations
    void merge_peerlist(const std::vector<PeerEntry> &peers, int64_t time_delta = 0);
    void set_peer_seen(uint64_t peer_id, const NetworkAddress &addr);
    void trim();

    // Serialization
    [[nodiscard]] auto serialize() const -> std::vector<uint8_t>;
    auto deserialize(std::span<const uint8_t> data) -> bool;

  private:
    bool allow_local_ip_ = false;

    // White list: sorted by last_seen descending
    std::vector<PeerEntry> white_list_;
    // Gray list: sorted by last_seen descending
    std::vector<PeerEntry> gray_list_;
    // Anchor list: for reconnection priority
    std::vector<PeerEntry> anchor_list_;
    // Address index for fast duplicate lookup
    std::map<NetworkAddress, size_t> addr_index_white_;
    std::map<NetworkAddress, size_t> addr_index_gray_;

    mutable std::mutex mutex_;

    static constexpr size_t kMaxWhite = 1000;
    static constexpr size_t kMaxGray = 5000;

    void sort_and_index();
  };

} // namespace p2p