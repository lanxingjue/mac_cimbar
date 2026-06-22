#ifndef QRFILE_ENCODER_PIPELINE_H
#define QRFILE_ENCODER_PIPELINE_H

#include <string>
#include <vector>

#include "src/core/config.h"
#include "src/core/types.h"

namespace qrfile {

/// ═══════════════════════════════════════════════════════════════
/// 编码管线 — 将文件编码为 cimbar 帧序列
///
/// 管线步骤：
///   1. 读取文件
///   2. zstd 压缩
///   3. 分片（如果 >33MB）
///   4. wirehair 喷泉码编码
///   5. Reed-Solomon 纠错编码
///   6. tile 映射（6 bit/tile: 4b 形状 + 2b 颜色）
///   7. 帧渲染输出
/// ═══════════════════════════════════════════════════════════════

class EncoderPipeline {
public:
    explicit EncoderPipeline(const Config& config = Config());

    /// 编码文件并输出到目录（PNG 序列）
    /// @param input_path 输入文件路径
    /// @param output_dir 输出目录
    void EncodeToPng(const std::string& input_path, const std::string& output_dir);

    /// 编码文件并启动窗口播放
    /// @param input_path 输入文件路径
    void EncodeAndPlay(const std::string& input_path);

    /// 获取编码统计
    struct Stats {
        int64_t original_size;
        int64_t compressed_size;
        int total_frames;
        double compression_ratio;
    };
    Stats last_stats() const { return last_stats_; }

private:
    Config config_;
    Stats last_stats_{};
};

}  // namespace qrfile

#endif  // QRFILE_ENCODER_PIPELINE_H
