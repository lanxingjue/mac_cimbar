#ifndef QRFILE_DECODER_PIPELINE_H
#define QRFILE_DECODER_PIPELINE_H

#include <string>
#include <vector>

#include "src/core/config.h"
#include "src/core/types.h"
#include "src/decoder/frame_capture.h"

namespace qrfile {

/// ═══════════════════════════════════════════════════════════════
/// 解码管线 — 从帧序列还原文件
///
/// 管线步骤：
///   1. 帧捕获（视频/图片/摄像头）
///   2. 定位 + 透视校正
///   3. tile 匹配 + 置信度排序
///   4. Reed-Solomon 纠错解码
///   5. wirehair 喷泉码重组
///   6. 分片合并（如果启用）
///   7. zstd 解压
/// ═══════════════════════════════════════════════════════════════

class DecoderPipeline {
public:
    explicit DecoderPipeline(const Config& config = Config());

    /// 从视频文件解码
    /// @param video_path 视频文件路径
    /// @param output_path 输出文件路径
    /// @param progress 可选进度回调
    bool DecodeFromVideo(const std::string& video_path, const std::string& output_path);

    /// 从图片序列解码
    /// @param image_paths 图片路径列表
    /// @param output_path 输出文件路径
    bool DecodeFromImages(const std::vector<std::string>& image_paths,
                          const std::string& output_path);

    /// 获取解码进度
    DecodeProgress progress() const { return progress_; }

private:
    Config config_;
    DecodeProgress progress_;

    bool DecodeFromCapture(FrameCapture& capture, const std::string& output_path);
};

}  // namespace qrfile

#endif  // QRFILE_DECODER_PIPELINE_H
