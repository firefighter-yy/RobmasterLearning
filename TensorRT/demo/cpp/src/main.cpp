/**
 * @file   main.cpp
 * @brief  TensorRT C++ 推理 Demo
 *
 * 演示如何使用 TRTInfer 类完成：
 *   1. 从 ONNX 构建引擎
 *   2. 加载已有引擎
 *   3. 执行推理
 *   4. 动态 shape 切换
 *
 * 配合 onnx2engine.py 生成的 simple_model.engine 使用。
 *
 * 编译与运行：
 *   cd TensorRT/demo
 *   python model.py           # 导出 ONNX
 *   python onnx2engine.py     # ONNX → TensorRT Engine
 *   cd cpp && mkdir build && cd build
 *   cmake .. && make
 *   ./bin/tensorrt_demo
 */

#include "../include/TRTInfer.hpp"
#include <cuda_runtime_api.h>
#include <chrono>
#include <iostream>
#include <numeric>
#include <vector>
#include <fstream>
#include <algorithm>
#include <cmath>

// 模型路径（由 Python demo 生成，在 model/ 目录下）
const std::string ONNX_PATH   = "../../model/simple_model.onnx";
const std::string ENGINE_PATH = "../../model/simple_model.engine";

// 网络参数（与 Python demo 一致）
const int INPUT_C = 3;
const int INPUT_H = 64;
const int INPUT_W = 64;
const int NUM_CLASSES = 10;

// ======================== 工具函数 ========================

static bool fileExists(const std::string &path) {
    std::ifstream f(path);
    return f.good();
}

static float *allocGpuMemory(size_t size) {
    float *ptr = nullptr;
    cudaMalloc((void **)&ptr, size * sizeof(float));
    return ptr;
}

struct GpuMemoryGuard {
    float *ptr;
    explicit GpuMemoryGuard(float *p) : ptr(p) {}
    ~GpuMemoryGuard() { if (ptr) cudaFree(ptr); }
};

static std::string dimsToString(const nvinfer1::Dims &dims) {
    std::string s = "(";
    for (int d = 0; d < dims.nbDims; ++d) {
        if (d > 0) s += ", ";
        if (dims.d[d] == -1) s += "?";
        else                  s += std::to_string(dims.d[d]);
    }
    s += ")";
    return s;
}

// ======================== Softmax ========================

static std::vector<float> softmax(const float *data, size_t n) {
    std::vector<float> result(n);
    float maxVal = *std::max_element(data, data + n);
    float sum = 0.0f;
    for (size_t i = 0; i < n; ++i) {
        result[i] = std::exp(data[i] - maxVal);
        sum += result[i];
    }
    for (size_t i = 0; i < n; ++i) result[i] /= sum;
    return result;
}

// ======================== 主函数 ========================

int main(int argc, char **argv) {
    std::cout << "==========================================" << std::endl;
    std::cout << "  TensorRT 10.x C++ 推理 Demo" << std::endl;
    std::cout << "  模型: 3 层卷积网络 (Conv → Conv → FC)" << std::endl;
    std::cout << "  输入: (batch, 3, 64, 64) → (batch, 10)" << std::endl;
    std::cout << "==========================================" << std::endl;

    // ── 0. 检查模型文件 ──────────────────────────────────
    if (!fileExists(ONNX_PATH) && !fileExists(ENGINE_PATH)) {
        std::cerr << "\n[ERROR] 未找到模型文件！请先运行以下命令生成:\n"
                  << "  cd TensorRT/demo && python model.py && python onnx2engine.py\n"
                  << std::endl;
        return -1;
    }

    // ── 1. 初始化推理引擎 ────────────────────────────────
    TRTInfer infer;
    bool ok = false;

    if (fileExists(ENGINE_PATH)) {
        std::cout << "\n[INFO] 加载已有引擎..." << std::endl;
        ok = infer.loadEngine(ENGINE_PATH);
    } else {
        std::cout << "\n[INFO] 从 ONNX 构建引擎..." << std::endl;
        ok = infer.buildEngine(ONNX_PATH, ENGINE_PATH, 8, INPUT_W, INPUT_H, true);
    }
    if (!ok) { std::cerr << "[ERROR] 引擎初始化失败" << std::endl; return -1; }

    // ── 2. 打印网络信息 ──────────────────────────────────
    std::cout << "\n[INFO] 网络信息:" << std::endl;
    for (int i = 0; i < infer.getNumInputs(); ++i)
        std::cout << "  输入 [" << i << "]: "
                  << infer.getInputName(i) << " "
                  << dimsToString(infer.getInputShape(i)) << std::endl;
    for (int i = 0; i < infer.getNumOutputs(); ++i)
        std::cout << "  输出 [" << i << "]: "
                  << infer.getOutputName(i) << " "
                  << dimsToString(infer.getOutputShape(i)) << std::endl;

    // ── 3. 分配 GPU 内存（batch=1） ─────────────────────
    nvinfer1::Dims inputDims  = infer.getInputShape(0);
    nvinfer1::Dims outputDims = infer.getOutputShape(0);
    if (inputDims.d[0] == -1)  inputDims.d[0] = 1;
    if (outputDims.d[0] == -1) outputDims.d[0] = 1;

    auto total = [](const nvinfer1::Dims &d) {
        return std::accumulate(d.d, d.d + d.nbDims, 1, std::multiplies<int>());
    };

    size_t inSz  = total(inputDims);
    size_t outSz = total(outputDims);

    float *d_in  = allocGpuMemory(inSz);
    float *d_out = allocGpuMemory(outSz);
    GpuMemoryGuard g_in(d_in), g_out(d_out);

    // ── 4. 准备输入数据（用随机数模拟预处理后的图像） ───
    std::vector<float> h_input(inSz);
    for (auto &v : h_input) v = static_cast<float>(rand()) / RAND_MAX;
    cudaMemcpy(d_in, h_input.data(), inSz * sizeof(float),
               cudaMemcpyHostToDevice);

    // ── 5. 推理 + Benchmark ────────────────────────────
    std::cout << "\n[INFO] 执行推理..." << std::endl;

    infer.setInputShape("input", inputDims);

    cudaStream_t stream;
    cudaStreamCreate(&stream);

    const int WARMUP = 10, ITERS = 100;

    // Warmup
    for (int i = 0; i < WARMUP; ++i)
        infer.infer({d_in}, {d_out}, stream);
    cudaStreamSynchronize(stream);

    // Benchmark
    auto t0 = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < ITERS; ++i)
        infer.infer({d_in}, {d_out}, stream);
    cudaStreamSynchronize(stream);
    auto t1 = std::chrono::high_resolution_clock::now();

    float ms = std::chrono::duration<float, std::milli>(t1 - t0).count() / ITERS;
    std::cout << "[INFO] 平均推理时间: " << ms << " ms" << std::endl;
    std::cout << "[INFO] FPS: " << 1000.0f / ms << std::endl;

    // ── 6. 后处理：Softmax → Top-5 ─────────────────────
    std::vector<float> h_out(outSz);
    cudaMemcpy(h_out.data(), d_out, outSz * sizeof(float),
               cudaMemcpyDeviceToHost);

    auto probs = softmax(h_out.data(), outSz);
    std::vector<std::pair<float, int>> scored;
    for (size_t i = 0; i < probs.size(); ++i)
        scored.emplace_back(probs[i], static_cast<int>(i));
    std::partial_sort(scored.begin(), scored.begin() + std::min(5, (int)scored.size()),
                      scored.end(), std::greater<>{});

    std::cout << "\n[INFO] Top-5 分类结果:" << std::endl;
    for (int i = 0; i < 5 && i < (int)scored.size(); ++i)
        std::cout << "   class " << scored[i].second
                  << "  confidence = " << scored[i].first << std::endl;

    // ── 7. 动态 batch 演示 ──────────────────────────────
    std::cout << "\n[INFO] 动态 batch 演示: 1 → 4" << std::endl;
    int batch4 = 4;
    inputDims.d[0]  = batch4;
    outputDims.d[0] = batch4;

    size_t bInSz  = inSz * batch4;
    size_t bOutSz = outSz * batch4;
    float *d_bin  = allocGpuMemory(bInSz);
    float *d_bout = allocGpuMemory(bOutSz);
    GpuMemoryGuard g_bin(d_bin), g_bout(d_bout);

    // 拷贝 4 份
    for (int b = 0; b < batch4; ++b)
        cudaMemcpy(d_bin + b * inSz, d_in, inSz * sizeof(float),
                   cudaMemcpyDeviceToDevice);

    infer.setInputShape("input", inputDims);
    infer.infer({d_bin}, {d_bout}, stream);
    cudaStreamSynchronize(stream);

    auto actualOut = infer.getOutputShape(0);
    std::cout << "[INFO] 输出形状: " << dimsToString(actualOut) << std::endl;

    cudaStreamDestroy(stream);
    std::cout << "\n[INFO] 全部完成！✓" << std::endl;
    return 0;
}
