cmake_minimum_required(VERSION 3.20)
project(qrfile VERSION 0.1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ─── libcimbar (builds cimbar, cimbar_send, cimbar_extract) ───
add_subdirectory(third_party/libcimbar)

# ─── QRFile custom code ────────────────────────────────────────

# Core config/types
add_library(qrfile_core
    src/core/config.cc
    src/core/config.h
    src/core/types.h
)
target_include_directories(qrfile_core PUBLIC ${CMAKE_SOURCE_DIR})

# Encoder
add_library(qrfile_encoder
    src/encoder/pipeline.cc
    src/encoder/pipeline.h
    src/encoder/shard.cc
    src/encoder/shard.h
)
target_link_libraries(qrfile_encoder PUBLIC qrfile_core)

# Decoder
add_library(qrfile_decoder
    src/decoder/pipeline.cc
    src/decoder/pipeline.h
    src/decoder/shard.cc
    src/decoder/shard.h
    src/decoder/frame_capture.cc
    src/decoder/frame_capture.h
)
target_link_libraries(qrfile_decoder PUBLIC qrfile_core)
target_link_libraries(qrfile_decoder PRIVATE
    OpenCV::opencv_core OpenCV::opencv_imgproc OpenCV::opencv_highgui OpenCV::opencv_imgcodecs OpenCV::opencv_videoio
)

# CLI tools
add_executable(qrfile_encode src/main_encode.cc)
target_link_libraries(qrfile_encode PRIVATE qrfile_encoder)

add_executable(qrfile_decode src/main_decode.cc)
target_link_libraries(qrfile_decode PRIVATE qrfile_decoder)

# Tests
enable_testing()
add_executable(test_pipeline
    tests/test_pipeline.cc
)
target_link_libraries(test_pipeline PRIVATE qrfile_encoder qrfile_decoder)
add_test(NAME pipeline COMMAND test_pipeline)

# ─── 编译提示 ──────────────────────────────────────────────────
message(STATUS "QRFile v${PROJECT_VERSION}")
message(STATUS "libcimbar targets will be built as subproject")
message(STATUS "To build libcimbar CLI: cd third_party/libcimbar && cmake . && make -j7")
