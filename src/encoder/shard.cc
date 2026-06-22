#include "src/encoder/shard.h"

#include <fstream>
#include <algorithm>
#include <cstring>

namespace qrfile {

ShardEncoder::ShardEncoder(int64_t max_shard_size)
    : max_shard_size_(max_shard_size) {}

std::vector<ShardEncoder::Shard> ShardEncoder::SplitFile(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::binary | std::ios::ate);
    if (!file) {
        throw std::runtime_error("无法打开文件: " + filepath);
    }

    original_size_ = file.tellg();
    file.seekg(0, std::ios::beg);

    std::vector<uint8_t> buffer(original_size_);
    file.read(reinterpret_cast<char*>(buffer.data()), original_size_);

    return SplitData(buffer);
}

std::vector<ShardEncoder::Shard> ShardEncoder::SplitData(const std::vector<uint8_t>& data) {
    original_size_ = static_cast<int64_t>(data.size());

    // 如果文件小于分片上限，则只有一个分片
    if (original_size_ <= max_shard_size_) {
        return {
            Shard{
                .id = 0,
                .total_shards = 1,
                .data = data,
                .original_offset = 0,
            }
        };
    }

    // 计算分片数
    int num_shards = (original_size_ + max_shard_size_ - 1) / max_shard_size_;
    std::vector<Shard> shards;
    shards.reserve(num_shards);

    for (int i = 0; i < num_shards; ++i) {
        int64_t offset = static_cast<int64_t>(i) * max_shard_size_;
        int64_t remaining = original_size_ - offset;
        int64_t this_size = std::min(remaining, max_shard_size_);

        Shard shard;
        shard.id = static_cast<uint16_t>(i);
        shard.total_shards = static_cast<uint16_t>(num_shards);
        shard.original_offset = offset;
        shard.data.resize(this_size);
        std::memcpy(shard.data.data(), data.data() + offset, this_size);

        shards.push_back(std::move(shard));
    }

    return shards;
}

}  // namespace qrfile
