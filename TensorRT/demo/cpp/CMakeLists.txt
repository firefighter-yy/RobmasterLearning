cmake_minimum_required(VERSION 3.10)
project(tensorrt_demo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 输出目录
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# ── 依赖查找 ───────────────────────────────────────────────
find_package(CUDA REQUIRED)

# TensorRT 库（系统路径：/usr/lib/x86_64-linux-gnu/）
find_library(NVINFER_LIB     nvinfer      PATHS /usr/lib/x86_64-linux-gnu)
find_library(NVONNX_LIB      nvonnxparser PATHS /usr/lib/x86_64-linux-gnu)

if(NOT NVINFER_LIB OR NOT NVONNX_LIB)
    message(FATAL_ERROR "未找到 TensorRT 库！请先安装："
                        "sudo apt install tensorrt-dev")
endif()

message(STATUS "TensorRT: ${NVINFER_LIB}")
message(STATUS "nvonnxparser: ${NVONNX_LIB}")

# ── 包含路径 ───────────────────────────────────────────────
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CUDA_INCLUDE_DIRS}
)

# ── 可执行文件 ─────────────────────────────────────────────
add_executable(tensorrt_demo
    src/main.cpp
    src/TRTInfer.cpp
)

target_link_libraries(tensorrt_demo
    ${NVINFER_LIB}
    ${NVONNX_LIB}
    ${CUDA_LIBRARIES}
    pthread
)

# ── 运行时库路径 ───────────────────────────────────────────
set_target_properties(tensorrt_demo PROPERTIES
    BUILD_RPATH "/usr/lib/x86_64-linux-gnu:/usr/local/cuda/lib64"
)
