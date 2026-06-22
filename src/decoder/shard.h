#ifndef QRFILE_DECODER_SHARD_H
#define QRFILE_DECODER_SHARD_H

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "src/core/types.h"

namespace qrfile {

/// ═══════════════════════════════════════════════════════════════
/// 分片解码器 — 将多个 32MB 分片重组为原始文件
/// ═══════════════════════════════════════════════════════════════

class ShardDecoder {
public:
    /// 添加一个解码完成的分片
    /// @param shard_id 分片 ID
    /// @param data 分片数据
    /// @param offset 在原始文件中的偏移量
    void AddShard(uint16_t shard_id, std::vector<uint8_t> data, uint64_t offset);

    /// 检查是否所有分片已就绪
    /// @param total_shards 总分片数
    bool IsComplete(uint16_t total_shards) const;

    /// 重组所有分片为原始文件
    /// @param total_shards 总分片数
    /// @return 原始文件数据
    std::vector<uint8_t> Merge(uint16_t total_shards) const;

    /// 将重组后的数据写入文件
    /// @param output_path 输出路径
    /// @param total_shards 总分片数
    void WriteToFile(const std::string& output_path, uint16_t total_shards) const;

    /// 获取已接收的分片数
    int received_count() const { return static_cast<int>(shards_.size()); }

private:
    struct ShardEntry {
        std::vector<uint8_t> data;
        uint64_t offset;
    };

    std::map<uint16_t, ShardEntry> shards_;
};

}  // namespace qrfile

#endif  // QRFILE_DECODER_SHARD_H
