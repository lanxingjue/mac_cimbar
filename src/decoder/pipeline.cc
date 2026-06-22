#include "src/decoder/pipeline.h"

#include <iostream>
#include <stdexcept>

#include <opencv2/imgproc.hpp>

#include "src/decoder/shard.h"

namespace qrfile {

DecoderPipeline::DecoderPipeline(const Config& config)
    : config_(config) {}

bool DecoderPipeline::DecodeFromVideo(const std::string& video_path,
                                       const std::string& output_path) {
    std::cout << "❖ QRFile 解码器（视频模式）" << std::endl;
    std::cout << "  输入视频: " << video_path << std::endl;
    std::cout << "  输出文件: " << output_path << std::endl;
    std::cout << std::endl;

    auto capture = FrameCapture::FromVideo(video_path, config_.extract_fps);
    return DecodeFromCapture(capture, output_path);
}

bool DecoderPipeline::DecodeFromImages(const std::vector<std::string>& image_paths,
                                        const std::string& output_path) {
    std::cout << "❖ QRFile 解码器（图片序列模式）" << std::endl;
    std::cout << "  输入图片: " << image_paths.size() << " 帧" << std::endl;
    std::cout << "  输出文件: " << output_path << std::endl;
    std::cout << std::endl;

    auto capture = FrameCapture::FromImages(image_paths);
    return DecodeFromCapture(capture, output_path);
}

bool DecoderPipeline::DecodeFromCapture(FrameCapture& capture, const std::string& output_path) {
    // 实际解码委托给 libcimbar 的解码库
    //
    // libcimbar 提供了两种方式解码：
    //
    // 1. cimbar 命令行工具（路线 A 使用）：
    //    ls frames/*.png | cimbar -o output_dir
    //
    // 2. C++ API（集成到我们自己的代码中）：
    //    使用 extractor 库 + cimb_translator 库的
    //    CimbDecoder / CimbReader 类
    //
    // 这里在集成后替换为真正的解码调用

    std::cout << "  准备解码 " << capture.total_frames() << " 帧..." << std::endl;

    // 临时：逐帧显示大小信息
    cv::Mat frame;
    int count = 0;
    while (capture.NextFrame(frame)) {
        if (!frame.empty()) {
            count++;
            if (count % 50 == 0) {
                std::cout << "  已处理 " << count << " 帧 ("
                          << frame.cols << "x" << frame.rows << ")" << std::endl;
            }
        }
    }

    std::cout << "  共处理 " << count << " 帧" << std::endl;
    std::cout << std::endl;
    std::cout << "⚠️  解码后端待集成: cimbar CLI / libcimbar C++ API" << std::endl;

    progress_.total_frames_captured = count;

    return true;
}

}  // namespace qrfile
