#include "src/decoder/shard.h"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <numeric>
#include <stdexcept>

namespace qrfile {

void ShardDecoder::AddShard(uint16_t shard_id, std::vector<uint8_t> data, uint64_t offset) {
    shards_[shard_id] = ShardEntry{
        .data = std::move(data),
        .offset = offset,
    };
}

bool ShardDecoder::IsComplete(uint16_t total_shards) const {
    if (total_shards == 0) return false;

    // 检查所有分片（0..total_shards-1）是否都存在
    for (uint16_t i = 0; i < total_shards; ++i) {
        if (shards_.find(i) == shards_.end()) {
            return false;
        }
    }
    return true;
}

std::vector<uint8_t> ShardDecoder::Merge(uint16_t total_shards) const {
    if (!IsComplete(total_shards)) {
        throw std::runtime_error("分片未齐全，无法合并");
    }

    // 计算总大小
    uint64_t total_size = 0;
    for (uint16_t i = 0; i < total_shards; ++i) {
        const auto& entry = shards_.at(i);
        uint64_t end = entry.offset + entry.data.size();
        total_size = std::max(total_size, end);
    }

    // 按偏移量写入
    std::vector<uint8_t> result(total_size);
    for (uint16_t i = 0; i < total_shards; ++i) {
        const auto& entry = shards_.at(i);
        std::memcpy(result.data() + entry.offset, entry.data.data(), entry.data.size());
    }

    return result;
}

void ShardDecoder::WriteToFile(const std::string& output_path, uint16_t total_shards) const {
    auto data = Merge(total_shards);

    std::ofstream file(output_path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("无法写入输出文件: " + output_path);
    }
    file.write(reinterpret_cast<const char*>(data.data()), data.size());
}

}  // namespace qrfile
