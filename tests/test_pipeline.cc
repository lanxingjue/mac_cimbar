/// ═══════════════════════════════════════════════════════════════
/// 编解码管线端到端测试
/// ═══════════════════════════════════════════════════════════════

#include <cassert>
#include <iostream>
#include <random>
#include <vector>

#include "src/encoder/shard.h"
#include "src/decoder/shard.h"

// ─── 分片协议测试 ──────────────────────────────────────────────
void test_shard_small() {
    std::cout << "测试: 小文件（不分片）..." << std::endl;

    std::vector<uint8_t> data(1000);
    for (int i = 0; i < 1000; ++i) data[i] = i & 0xFF;

    qrfile::ShardEncoder encoder(32 * 1024 * 1024);
    auto shards = encoder.SplitData(data);

    assert(shards.size() == 1);
    assert(shards[0].id == 0);
    assert(shards[0].total_shards == 1);
    assert(shards[0].data.size() == 1000);

    qrfile::ShardDecoder decoder;
    decoder.AddShard(0, shards[0].data, 0);
    assert(decoder.IsComplete(1));

    auto reconstructed = decoder.Merge(1);
    assert(reconstructed.size() == 1000);
    assert(memcmp(reconstructed.data(), data.data(), 1000) == 0);

    std::cout << "  ✅ 通过" << std::endl;
}

void test_shard_large() {
    std::cout << "测试: 大文件（3 分片）..." << std::endl;

    // 用 65MB 数据测试（分 3 片，每片 32MB）
    constexpr int64_t kDataSize = 65LL * 1024 * 1024;
    std::vector<uint8_t> data(kDataSize);
    for (int64_t i = 0; i < kDataSize; ++i) {
        data[i] = static_cast<uint8_t>(i & 0xFF);
    }

    qrfile::ShardEncoder encoder(32 * 1024 * 1024);
    auto shards = encoder.SplitData(data);

    // 应该有 3 个分片 (32MB + 32MB + 1MB)
    assert(shards.size() == 3);
    assert(shards[0].id == 0);
    assert(shards[2].id == 2);
    assert(shards[0].total_shards == 3);

    // 用解码器逐个接收（模拟乱序到达）
    qrfile::ShardDecoder decoder;
    decoder.AddShard(2, shards[2].data, shards[2].original_offset);
    assert(!decoder.IsComplete(3));  // 还没齐全
    decoder.AddShard(0, shards[0].data, shards[0].original_offset);
    decoder.AddShard(1, shards[1].data, shards[1].original_offset);
    assert(decoder.IsComplete(3));   // 齐全了

    auto reconstructed = decoder.Merge(3);
    assert(reconstructed.size() == kDataSize);

    // 验证内容 — 只验证首尾和几个检查点
    assert(reconstructed[0] == data[0]);
    assert(reconstructed[kDataSize - 1] == data[kDataSize - 1]);
    assert(reconstructed[32 * 1024 * 1024] == data[32 * 1024 * 1024]);

    std::cout << "  ✅ 通过" << std::endl;
}

void test_shard_empty() {
    std::cout << "测试: 空文件..." << std::endl;

    std::vector<uint8_t> data;

    qrfile::ShardEncoder encoder;
    auto shards = encoder.SplitData(data);

    assert(shards.size() == 1);
    assert(shards[0].data.empty());

    qrfile::ShardDecoder decoder;
    decoder.AddShard(0, shards[0].data, 0);
    assert(decoder.IsComplete(1));

    auto reconstructed = decoder.Merge(1);
    assert(reconstructed.empty());

    std::cout << "  ✅ 通过" << std::endl;
}

int main() {
    std::cout << "═══════════════════════════════════════════════" << std::endl;
    std::cout << " QRFile Pipeline Tests" << std::endl;
    std::cout << "═══════════════════════════════════════════════" << std::endl;
    std::cout << std::endl;

    test_shard_small();
    test_shard_large();
    test_shard_empty();

    std::cout << std::endl;
    std::cout << "✅ 所有测试通过!" << std::endl;
    return 0;
}
