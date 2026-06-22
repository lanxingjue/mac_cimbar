/// ═══════════════════════════════════════════════════════════════
/// qrfile_encode — 编码 CLI
/// ═══════════════════════════════════════════════════════════════

#include <iostream>
#include <string>
#include <unordered_map>

#include "src/encoder/pipeline.h"
#include "src/core/config.h"

void print_usage(const char* prog) {
    std::cout << "用法: " << prog << " <输入文件> [选项]" << std::endl;
    std::cout << std::endl;
    std::cout << "选项:" << std::endl;
    std::cout << "  -o, --output DIR    输出目录 (PNG 序列模式)" << std::endl;
    std::cout << "  --ecc N             ECC 纠错等级 15-45 (默认 30)" << std::endl;
    std::cout << "  --colors N          颜色数 4 或 8 (默认 4)" << std::endl;
    std::cout << "  --window            启动窗口播放 (默认)" << std::endl;
    std::cout << "  --png               输出为 PNG 图片序列" << std::endl;
    std::cout << "  --help              显示此帮助" << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    std::string input_file;
    std::string output_dir;
    bool png_mode = false;
    bool window_mode = true;  // default

    std::unordered_map<std::string, std::string> config_args;

    // 简单参数解析
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            print_usage(argv[0]);
            return 0;
        } else if (arg == "--output" || arg == "-o") {
            if (i + 1 < argc) output_dir = argv[++i];
        } else if (arg == "--window") {
            window_mode = true;
            png_mode = false;
        } else if (arg == "--png") {
            png_mode = true;
            window_mode = false;
        } else if (arg == "--ecc" && i + 1 < argc) {
            config_args["ecc"] = argv[++i];
        } else if (arg == "--colors" && i + 1 < argc) {
            config_args["colors"] = argv[++i];
        } else if (input_file.empty()) {
            input_file = arg;
        }
    }

    if (input_file.empty()) {
        std::cerr << "错误: 未指定输入文件" << std::endl;
        return 1;
    }

    try {
        auto config = qrfile::Config::FromArgs(config_args);
        qrfile::EncoderPipeline pipeline(config);

        if (png_mode) {
            if (output_dir.empty()) output_dir = "output_frames";
            pipeline.EncodeToPng(input_file, output_dir);
        } else {
            pipeline.EncodeAndPlay(input_file);
        }
    } catch (const std::exception& e) {
        std::cerr << "错误: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
