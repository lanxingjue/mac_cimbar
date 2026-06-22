#include "src/encoder/pipeline.h"

#include <fstream>
#include <iostream>
#include <stdexcept>

namespace qrfile {

EncoderPipeline::EncoderPipeline(const Config& config)
    : config_(config) {}

void EncoderPipeline::EncodeToPng(const std::string& input_path, const std::string& output_dir) {
    std::cout << "❖ QRFile 编码器" << std::endl;
    std::cout << "  输入: " << input_path << std::endl;
    std::cout << "  输出: " << output_dir << std::endl;
    std::cout << std::endl;

    // 步骤 1: 读取文件
    std::ifstream file(input_path, std::ios::binary | std::ios::ate);
    if (!file) {
        throw std::runtime_error("无法打开文件: " + input_path);
    }
    auto size = file.tellg();
    file.seekg(0, std::ios::beg);
    std::vector<uint8_t> file_data(size);
    file.read(reinterpret_cast<char*>(file_data.data()), size);

    std::cout << "  文件大小: " << size << " bytes" << std::endl;

    // 步骤 2: 分片决策
    bool needs_sharding = size > kShardMaxSize;
    if (needs_sharding) {
        std::cout << "  文件 > 32MB，启用分片模式" << std::endl;
    }

    // libcimbar 的 cimbar CLI 工具负责实际的编码渲染
    // 通过调用 cimbar_send 或 cimbar --encode 完成
    // （此 pipeline 是上层封装，实际编码委托给 libcimbar）

    last_stats_.original_size = size;
    last_stats_.compressed_size = size;  // libcimbar 内部处理压缩
    last_stats_.compression_ratio = 1.0;
    last_stats_.total_frames = 0;

    // libcimbar 执行编码:
    // cimbar --encode -i input -o output_prefix
    //
    // 在我们的 shard 模式下:
    // for each shard:
    //   cimbar --encode -i shard_file -o output_prefix_shardN
    //
    // 后面集成时会将这里的委托逻辑换成直接调用 libcimbar C++ API
}

void EncoderPipeline::EncodeAndPlay(const std::string& input_path) {
    // 委托给 cimbar_send
    // cimbar_send <input_file>
    std::cout << "启动编码器窗口: cimbar_send " << input_path << std::endl;
    std::cout << "（libcimbar 集成后实现）" << std::endl;
}

}  // namespace qrfile
