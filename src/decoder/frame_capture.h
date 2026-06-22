#ifndef QRFILE_DECODER_FRAME_CAPTURE_H
#define QRFILE_DECODER_FRAME_CAPTURE_H

#include <string>
#include <vector>

#include <opencv2/core.hpp>

namespace qrfile {

/// ═══════════════════════════════════════════════════════════════
/// 帧捕获器 — 从多种来源获取帧
///
/// 支持三种输入模式：
///   1. 视频文件（路线 A：录屏解码）
///   2. 图片序列（glob 模式：frame_*.png）
///   3. 摄像头实时流（路线 B：PWA 解码）
/// ═══════════════════════════════════════════════════════════════

class FrameCapture {
public:
    enum class SourceType {
        kVideo,         // 视频文件
        kImageSequence, // 图片序列
        kCamera,        // 摄像头（PWA 模式）
    };

    /// 从视频文件创建
    static FrameCapture FromVideo(const std::string& video_path, double fps = 5.0);

    /// 从图片序列创建（glob 模式）
    static FrameCapture FromImages(const std::vector<std::string>& image_paths);

    /// 从摄像头创建
    static FrameCapture FromCamera(int camera_id = 0);

    /// 获取下一帧
    /// @param frame 输出帧
    /// @return true 如果成功获取
    bool NextFrame(cv::Mat& frame);

    /// 获取总帧数（仅对图片序列有效）
    int total_frames() const { return total_frames_; }

    /// 获取当前帧索引
    int current_frame() const { return current_frame_; }

    /// 获取来源类型
    SourceType type() const { return type_; }

private:
    FrameCapture() = default;

    SourceType type_;
    int current_frame_ = 0;
    int total_frames_ = 0;

    // 视频捕获（OpenCV VideoCapture）
    cv::VideoCapture video_capture_;

    // 图片序列
    std::vector<std::string> image_paths_;

    // 摄像头
    int camera_id_ = 0;
};

}  // namespace qrfile

#endif  // QRFILE_DECODER_FRAME_CAPTURE_H
