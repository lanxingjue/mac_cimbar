#ifndef QRFILE_ENCODER_SHARD_H
#define QRFILE_ENCODER_SHARD_H

#include <cstdint>
#include <string>
#include <vector>

#include "src/core/types.h"

namespace qrfile {

/// ═══════════════════════════════════════════════════════════════
/// 分片编码器 — 将大文件切分为 32MB 分片
///
/// libcimbar 的 wirehair 喷泉码限制单文件最大 33MB。
/// 此模块将 >33MB 文件切为多个 32MB 分片，每个分片独立编解码。
/// 接收端按 shard_id 重组后拼接还原。
/// ═══════════════════════════════════════════════════════════════

class ShardEncoder {
public:
    struct Shard {
        uint16_t id;                    // 分片 ID
        uint16_t total_shards;          // 总分片数
        std::vector<uint8_t> data;      // 分片数据（压缩后）
        uint64_t original_offset;       // 在原始文件中的偏移量
    };

    /// 构造函数
    /// @param max_shard_size 每分片最大字节数（默认 32MB）
    explicit ShardEncoder(int64_t max_shard_size = kShardMaxSize);

    /// 将文件切分为分片
    /// @param filepath 输入文件路径
    /// @return 分片列表
    std::vector<Shard> SplitFile(const std::string& filepath);

    /// 将内存数据切分为分片
    /// @param data 输入数据
    /// @return 分片列表
    std::vector<Shard> SplitData(const std::vector<uint8_t>& data);

    /// 获取原始文件总大小
    int64_t original_size() const { return original_size_; }

private:
    int64_t max_shard_size_;
    int64_t original_size_ = 0;
};

}  // namespace qrfile

#endif  // QRFILE_ENCODER_SHARD_H
