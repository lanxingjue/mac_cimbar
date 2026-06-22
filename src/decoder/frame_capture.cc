#include "src/decoder/frame_capture.h"

#include <algorithm>
#include <stdexcept>

#include <opencv2/imgcodecs.hpp>
#include <opencv2/videoio.hpp>

namespace qrfile {

FrameCapture FrameCapture::FromVideo(const std::string& video_path, double fps) {
    FrameCapture cap;
    cap.type_ = SourceType::kVideo;
    cap.video_capture_.open(video_path);

    if (!cap.video_capture_.isOpened()) {
        throw std::runtime_error("无法打开视频文件: " + video_path);
    }

    // 如果指定了 fps，设置帧率
    if (fps > 0) {
        cap.video_capture_.set(cv::CAP_PROP_FPS, fps);
    }

    cap.total_frames_ = static_cast<int>(cap.video_capture_.get(cv::CAP_PROP_FRAME_COUNT));
    return cap;
}

FrameCapture FrameCapture::FromImages(const std::vector<std::string>& image_paths) {
    FrameCapture cap;
    cap.type_ = SourceType::kImageSequence;
    cap.image_paths_ = image_paths;
    cap.total_frames_ = static_cast<int>(image_paths.size());

    // 按文件名排序（确保 frame_0001, frame_0002, ... 顺序）
    std::sort(cap.image_paths_.begin(), cap.image_paths_.end());

    return cap;
}

FrameCapture FrameCapture::FromCamera(int camera_id) {
    FrameCapture cap;
    cap.type_ = SourceType::kCamera;
    cap.camera_id_ = camera_id;
    cap.video_capture_.open(camera_id);

    if (!cap.video_capture_.isOpened()) {
        throw std::runtime_error("无法打开摄像头 #" + std::to_string(camera_id));
    }

    return cap;
}

bool FrameCapture::NextFrame(cv::Mat& frame) {
    switch (type_) {
        case SourceType::kVideo:
        case SourceType::kCamera: {
            bool ok = video_capture_.read(frame);
            if (ok) current_frame_++;
            return ok;
        }

        case SourceType::kImageSequence: {
            if (current_frame_ >= total_frames_) {
                return false;
            }
            frame = cv::imread(image_paths_[current_frame_]);
            if (frame.empty()) {
                return false;
            }
            current_frame_++;
            return true;
        }
    }
    return false;
}

}  // namespace qrfile
