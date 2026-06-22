#include "src/core/config.h"

namespace qrfile {

Config Config::FromArgs(const std::unordered_map<std::string, std::string>& args) {
    Config cfg;

    for (const auto& [key, value] : args) {
        if (key == "ecc") {
            int v = std::stoi(value);
            if (v >= 15 && v <= 45) cfg.ecc_level = v;
        } else if (key == "colors") {
            int v = std::stoi(value);
            if (v == 4) { cfg.color_count = 4; cfg.color_bits = 2; }
            else if (v == 8) { cfg.color_count = 8; cfg.color_bits = 3; }
        } else if (key == "compression") {
            int v = std::stoi(value);
            if (v >= 1 && v <= 22) cfg.compression_level = v;
        } else if (key == "threads") {
            int v = std::stoi(value);
            if (v >= 1 && v <= 16) cfg.decode_threads = v;
        } else if (key == "fps") {
            double v = std::stod(value);
            if (v > 0 && v <= 60) cfg.extract_fps = v;
        }
    }

    return cfg;
}

std::string Config::ToString() const {
    std::string result;
    result += "ecc=" + std::to_string(ecc_level);
    result += ", colors=" + std::to_string(color_count);
    result += ", compression=" + std::to_string(compression_level);
    result += ", threads=" + std::to_string(decode_threads);
    result += ", fps=" + std::to_string(extract_fps);
    if (enable_sharding) {
        result += ", sharding=enabled";
    }
    return result;
}

}  // namespace qrfile
