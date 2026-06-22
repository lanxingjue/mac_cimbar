/// ═══════════════════════════════════════════════════════════════
/// qrfile_decode — 解码 CLI
/// ═══════════════════════════════════════════════════════════════

#include <iostream>
#include <vector>
#include <string>

#include "src/decoder/pipeline.h"
#include "src/core/config.h"

void print_usage(const char* prog) {
    std::cout << "用法: " << prog << " <输入> [选项]" << std::endl;
    std::cout << std::endl;
    std::cout << "输入模式:" << std::endl;
    std::cout << "  视频文件.mp4          从视频解码" << std::endl;
    std::cout << "  图片目录/            从目录中的 PNG 序列解码" << std::endl;
    std::cout << std::endl;
    std::cout << "选项:" << std::endl;
    std::cout << "  -o, --output FILE    输出文件路径" << std::endl;
    std::cout << "  --fps N              抽帧帧率 (默认 5)" << std::endl;
    std::cout << "  --help               显示此帮助" << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    std::string input;
    std::string output_file = "output_file";
    double fps = 5.0;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            print_usage(argv[0]);
            return 0;
        } else if (arg == "--output" || arg == "-o") {
            if (i + 1 < argc) output_file = argv[++i];
        } else if (arg == "--fps" && i + 1 < argc) {
            fps = std::stod(argv[++i]);
        } else if (input.empty()) {
            input = arg;
        }
    }

    if (input.empty()) {
        std::cerr << "错误: 未指定输入" << std::endl;
        return 1;
    }

    try {
        qrfile::Config config;
        config.extract_fps = fps;
        qrfile::DecoderPipeline pipeline(config);

        bool is_video = input.ends_with(".mp4") || input.ends_with(".mov")
                     || input.ends_with(".avi") || input.ends_with(".mkv");

        bool ok;
        if (is_video) {
            ok = pipeline.DecodeFromVideo(input, output_file);
        } else {
            // 从目录读取图片
            std::vector<std::string> images;
            // todo: glob 匹配 input/*.png
            ok = pipeline.DecodeFromImages(images, output_file);
        }

        return ok ? 0 : 1;

    } catch (const std::exception& e) {
        std::cerr << "错误: " << e.what() << std::endl;
        return 1;
    }
}
