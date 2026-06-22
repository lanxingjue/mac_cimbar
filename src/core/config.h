#ifndef QRFILE_CONFIG_H
#define QRFILE_CONFIG_H

#include <string>
#include <unordered_map>

namespace qrfile {

/// ═══════════════════════════════════════════════════════════════
/// 运行时配置（可序列化）
/// ═══════════════════════════════════════════════════════════════

struct Config {
    // ─── 编码参数 ───
    int ecc_level = 30;                 // Reed-Solomon ECC 等级 (15-45)
    int color_count = 4;                // 颜色数 (4 or 8)
    int symbol_bits = 4;                // 形状符号位数
    int color_bits = 2;                 // 颜色位数 (log2(color_count))
    bool use_fountain = true;           // 启用喷泉码
    int fountain_payload = 7440;        // 每喷泉帧载荷

    // ─── 分片参数 ───
    bool enable_sharding = false;       // 启用分片（>33MB 自动开启）
    int64_t max_shard_size = 32 * 1024 * 1024;  // 每分片上限

    // ─── 压缩参数 ───
    int compression_level = 3;          // zstd 压缩等级 (1-22)

    // ─── 解码参数 ───
    int decode_threads = 4;             // 解码线程数
    double extract_fps = 5.0;           // 从视频抽帧的帧率

    // ─── 显示参数 ───
    int display_fps = 10;               // 编码器播放帧率
    bool fullscreen = true;             // 全屏播放

    // ─── 从键值对解析 ───
    static Config FromArgs(const std::unordered_map<std::string, std::string>& args);

    // ─── 序列化为字符串 ───
    std::string ToString() const;
};

}  // namespace qrfile

#endif  // QRFILE_CONFIG_H
