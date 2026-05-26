#pragma once

#include <cstdint>
#include <cstddef>

namespace consensus {

// Chain parameters (CryptoNoteConfig)
inline constexpr uint64_t kMaxBlockNumber          = 500000000;
inline constexpr size_t   kMaxBlockBlobSize        = 500000000;
inline constexpr size_t   kMaxTxSize               = 1000000000;
inline constexpr uint64_t kAddressPrefix            = 0x7ad4;
inline constexpr size_t   kMinedMoneyUnlockWindow  = 10;
inline constexpr uint64_t kBlockFutureTimeLimit    = 60 * 60 * 2;
inline constexpr uint64_t kBlockFutureTimeLimitV1  = 360;
inline constexpr uint64_t kDefaultTxSpendableAge   = 10;

inline constexpr size_t   kTimestampCheckWindow    = 30;
inline constexpr size_t   kTimestampCheckWindowV1  = 11;

inline constexpr uint64_t kMoneySupply             = UINT64_C(200000000000000);
inline constexpr uint64_t kCoin                    = UINT64_C(1000000);
inline constexpr uint64_t kPoint                   = UINT64_C(1000);
inline constexpr uint64_t kMinimumFee              = UINT64_C(10);
inline constexpr uint64_t kMinimumFeeV1            = UINT64_C(100);
inline constexpr uint64_t kMinimumFeeV2            = UINT64_C(1000);
inline constexpr uint64_t kDefaultDustThreshold    = UINT64_C(10);

inline constexpr uint64_t kDifficultyTarget        = 120;
inline constexpr size_t   kDifficultyWindow        = 720;
inline constexpr size_t   kDifficultyWindowV3      = 60;
inline constexpr size_t   kDifficultyWindowV4      = 60;
inline constexpr size_t   kDifficultyBlocksCount   = 61;
inline constexpr size_t   kDifficultyBlocksCountV1 = 61;
inline constexpr size_t   kDifficultyCut           = 60;
inline constexpr size_t   kDifficultyLag           = 15;

inline constexpr size_t   kRewardBlocksWindow      = 100;
inline constexpr size_t   kBlockGrantedFullRewardZone = 100000;
inline constexpr size_t   kCoinbaseBlobReservedSize   = 600;
inline constexpr size_t   kDisplayDecimalPlaces    = 6;

inline constexpr uint64_t kDepositMinAmount        = 1 * kCoin;
inline constexpr uint32_t kDepositMinTerm          = 5040;
inline constexpr uint32_t kDepositMaxTerm          = 1 * 12 * 21900;
inline constexpr uint32_t kDepositMaxTermV1        = 64800 * 20;
inline constexpr uint32_t kDepositMinTermV3        = 21900;
inline constexpr uint32_t kDepositMaxTermV3        = 1 * 12 * 21900;
inline constexpr uint32_t kDepositHeightV3         = 413400;
inline constexpr uint32_t kDepositHeightV4         = 1162162;
inline constexpr uint32_t kBlockWithMissingInterest = 425799;

inline constexpr uint64_t kStartBlockReward        = UINT64_C(5000) * kPoint;
inline constexpr uint64_t kFoundationTrust         = UINT64_C(12000000) * kCoin;
inline constexpr uint64_t kMaxBlockReward          = UINT64_C(15) * kCoin;
inline constexpr uint64_t kMaxBlockRewardV1        = UINT64_C(6) * kCoin;
inline constexpr uint64_t kRewardIncreaseInterval  = UINT64_C(21900);

inline constexpr size_t   kMaxBlockSizeInitial     = kBlockGrantedFullRewardZone * 10;
inline constexpr uint64_t kMaxBlockSizeGrowthNum   = 100 * 1024;
inline constexpr uint64_t kMaxBlockSizeGrowthDenom = 365 * 24 * 60 * 60 / kDifficultyTarget;

inline constexpr uint64_t kLockedTxAllowedDeltaBlocks = 1;
inline constexpr uint64_t kLockedTxAllowedDeltaSeconds = kDifficultyTarget * kLockedTxAllowedDeltaBlocks;

inline constexpr size_t   kFusionTxMaxSize         = kBlockGrantedFullRewardZone * 30 / 100;
inline constexpr size_t   kFusionTxMinInputCount   = 12;
inline constexpr size_t   kFusionTxMinInOutRatio   = 4;

// Upgrade heights
inline constexpr uint64_t kUpgradeHeightV2 = 1;
inline constexpr uint64_t kUpgradeHeightV3 = 12750;    // CryptoNight-Fast
inline constexpr uint64_t kUpgradeHeightV4 = 45000;    // MixIn 2
inline constexpr uint64_t kUpgradeHeightV5 = 98160;    // Deposits 2.0
inline constexpr uint64_t kUpgradeHeightV6 = 104200;   // LWMA3
inline constexpr uint64_t kUpgradeHeightV7 = 195765;   // CryptoNight-Conceal
inline constexpr uint64_t kUpgradeHeightV8 = 661300;   // LWMA1, CN-GPU, Halving

// Block versions
inline constexpr uint8_t kBlockMajorVersion1 = 1;
inline constexpr uint8_t kBlockMajorVersion2 = 2;
inline constexpr uint8_t kBlockMajorVersion3 = 3;
inline constexpr uint8_t kBlockMajorVersion4 = 4;  // LWMA3
inline constexpr uint8_t kBlockMajorVersion7 = 7;  // CN-Conceal
inline constexpr uint8_t kBlockMajorVersion8 = 8;  // LWMA1, CN-GPU, Halving
inline constexpr uint8_t kBlockMinorVersion0 = 0;
inline constexpr uint8_t kBlockMinorVersion1 = 1;

// Transaction versions
inline constexpr uint8_t kTxVersion1 = 1;
inline constexpr uint8_t kTxVersion2 = 2;
inline constexpr uint8_t kTxVersion3 = 3;

// Ring size
inline constexpr size_t kMinimumMixin = 5;

// Mempool
inline constexpr uint64_t kMempoolTxLiveTime        = 60 * 60 * 12;
inline constexpr uint64_t kMempoolTxFromAltLiveTime = 60 * 60 * 12;
inline constexpr uint64_t kForgetTxDeletedPeriods   = 7;

// Genesis
inline constexpr uint32_t kGenesisNonce    = 10000;
inline constexpr uint64_t kGenesisTimestamp = 1527078920;

// Network
inline constexpr int kP2pDefaultPort  = 15000;
inline constexpr int kRpcDefaultPort  = 16000;
inline constexpr int kTestnetP2pPort  = 15500;
inline constexpr int kTestnetRpcPort  = 16600;

// Helper functions
// Get the expected block major version for a given height
[[nodiscard]] inline constexpr auto get_block_major_version(uint32_t height) -> uint8_t
{
    if (height > kUpgradeHeightV8)
        return kBlockMajorVersion8;
    if (height > kUpgradeHeightV7)
        return kBlockMajorVersion7;
    if (height > kUpgradeHeightV6)
        return kBlockMajorVersion4;
    if (height > kUpgradeHeightV3)
        return kBlockMajorVersion3;
    if (height > kUpgradeHeightV2)
        return kBlockMajorVersion2;
    return kBlockMajorVersion1;
}

// Get the minimum fee for a given height
[[nodiscard]] inline constexpr auto get_minimum_fee(uint32_t height) -> uint64_t {
    if (height >= kUpgradeHeightV8) return kMinimumFeeV2;
    if (height >= kUpgradeHeightV3) return kMinimumFeeV1;
    return kMinimumFee;
}

} // namespace consensus