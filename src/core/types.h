#ifndef QRFILE_TYPES_H
#define QRFILE_TYPES_H

#include <cstdint>
#include <string>
#include <vector>

namespace qrfile {

/// ═══════════════════════════════════════════════════════════════
/// 编解码常量
/// ═══════════════════════════════════════════════════════════════

// libcimbar 帧参数（继承自 cimbar format）
constexpr int kTileGridSize = 128;          // 128x128 tiles
constexpr int kTilePx = 8;                  // each tile 8x8 px
constexpr int kSpacingPx = 1;               // 1px gap between tiles
constexpr int kFramePx = 1024;              // 1024x1024 px per frame

// 数据承载
constexpr int kTilesPerFrame = 12400;       // data tiles per frame
constexpr int kBitsPerTile = 6;             // 4 shape-bits + 2 color-bits
constexpr int kBytesPerFrame = 9300;        // raw bytes before ECC
constexpr int kEccRatio = 30;               // default ECC: 30/155
constexpr int kEccBlock = 155;
constexpr int kDataPerBlock = kEccBlock - kEccRatio;  // 125 bytes
constexpr int kPayloadPerFrame = 7500;      // usable bytes per frame after ECC

// 喷泉码（wirehair）
constexpr int kFountainPayload = 7440;      // bytes per fountain frame
constexpr int kFountainOverhead = 6;        // fountain header bytes per 744 bytes

// 分片协议头（用于 >33MB 文件）
constexpr int kShardHeaderSize = 4;         // 2-byte shard-id + 2-byte offset
constexpr int kShardPayloadPerFrame = kFountainPayload - kShardHeaderSize;
constexpr int64_t kShardMaxSize = 32 * 1024 * 1024;  // 32 MB per shard

// 文件类型标记
enum class FileType : uint8_t {
    kRaw = 0,
    kZstd = 1,
    kBrotli = 2,
};

/// ═══════════════════════════════════════════════════════════════
/// 帧元数据
/// ═══════════════════════════════════════════════════════════════

struct FrameMeta {
    uint32_t frame_id;          // 喷泉帧序号
    uint16_t shard_id;          // 分片 ID（0 = 单文件，>0 = 多分片）
    FileType compression;       // 压缩类型
    uint64_t original_size;     // 原始文件大小
    uint32_t checksum;          // 数据校验（CRC32）
};

/// ═══════════════════════════════════════════════════════════════
/// 解码状态
/// ═══════════════════════════════════════════════════════════════

struct DecodeProgress {
    int total_shards = 0;               // 总分片数
    int completed_shards = 0;           // 已完成分片数
    int total_frames_captured = 0;      // 捕获总帧数
    int unique_frames_decoded = 0;      // 唯一帧解码数
    int frames_needed = 0;              // 需要帧数
    std::string last_error;             // 最后错误信息
};

}  // namespace qrfile

#endif  // QRFILE_TYPES_H
