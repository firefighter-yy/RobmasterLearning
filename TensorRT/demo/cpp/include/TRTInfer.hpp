#ifndef TRT_INFER_HPP
#define TRT_INFER_HPP

/**
 * @file   TRTInfer.hpp
 * @brief  TensorRT 10.x 推理封装类
 *
 * 提供从 ONNX 构建引擎、加载序列化引擎、执行推理的完整接口。
 * 使用 TensorRT 10.x 新 API（setTensorAddress、execute_async_v3）。
 *
 * 对应学习笔记：TensorRT/学习.md
 *
 * 用法示例：
 * @code
 *   TRTInfer infer;
 *   // 方式一：从 ONNX 构建
 *   infer.buildEngine("model.onnx", 1, 640, 640);
 *   // 方式二：加载已有引擎
 *   infer.loadEngine("model.engine");
 *
 *   // 推理
 *   float *input_gpu, *output_gpu;
 *   cudaMalloc(&input_gpu, ...);
 *   cudaMalloc(&output_gpu, ...);
 *   infer.infer({input_gpu}, {output_gpu});
 * @endcode
 */

#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <cassert>
#include <cuda_runtime_api.h>
#include <NvInfer.h>
#include <NvOnnxParser.h>

/**
 * @brief TensorRT 日志包装器
 */
class TRTLogger : public nvinfer1::ILogger {
public:
    void log(Severity severity, const char *msg) noexcept override {
        // 过滤掉 INFO 级别的构建细节日志
        if (severity > Severity::kINFO)
            return;
        switch (severity) {
            case Severity::kINTERNAL_ERROR:
            case Severity::kERROR:
                std::cerr << "[TRT ERROR] " << msg << std::endl;
                break;
            case Severity::kWARNING:
                std::cout << "[TRT WARN]  " << msg << std::endl;
                break;
            case Severity::kINFO:
                std::cout << "[TRT INFO]  " << msg << std::endl;
                break;
            default:
                break;
        }
    }
};

/**
 * @brief TensorRT 推理引擎封装
 *
 * 生命周期：Logger → Runtime → Engine → Context
 * 使用 RAII 管理，调用 uninit() 或析构时自动清理。
 */
class TRTInfer {
public:
    TRTInfer();
    ~TRTInfer();

    // 禁止拷贝
    TRTInfer(const TRTInfer &) = delete;
    TRTInfer &operator=(const TRTInfer &) = delete;

    // ==================== 引擎构建与加载 ====================

    /**
     * @brief 从 ONNX 构建引擎并序列化到文件
     * @param onnxPath   ONNX 模型路径
     * @param enginePath 输出引擎路径（可选，空则不保存）
     * @param maxBatch   最大 batch size（动态 shape 的 MAX）
     * @param width      输入图像宽度
     * @param height     输入图像高度
     * @param useFP16    是否启用 FP16
     * @return true 成功
     */
    bool buildEngine(const std::string &onnxPath,
                     const std::string &enginePath = "",
                     int maxBatch = 8,
                     int width = 640,
                     int height = 640,
                     bool useFP16 = true);

    /**
     * @brief 加载序列化引擎文件
     * @param enginePath .engine 文件路径
     * @return true 成功
     */
    bool loadEngine(const std::string &enginePath);

    // ==================== 推理接口 ====================

    /**
     * @brief 执行推理
     * @param inputs  GPU 上输入数据指针的数组
     * @param outputs GPU 上输出数据指针的数组
     * @param stream  CUDA 流（nullptr 则使用默认流）
     * @return true 成功
     *
     * 注意：调用前必须已用 setTensorAddress() 绑定过，
     *       或者 inputs/outputs 顺序、数量与引擎 I/O 一致。
     */
    bool infer(const std::vector<float *> &inputs,
               const std::vector<float *> &outputs,
               cudaStream_t stream = nullptr);

    // ==================== 动态 Shape ====================

    /**
     * @brief 设置输入张量形状（用于动态 batch）
     * @param name 张量名称
     * @param dims 新形状
     */
    void setInputShape(const std::string &name, const nvinfer1::Dims &dims);

    /**
     * @brief 绑定张量 GPU 地址
     * @param name 张量名称
     * @param ptr  GPU 内存指针
     *
     * 10.x 新 API 替代了旧的 enqueueV2(bindings) 方式。
     * 每帧推理前都可调用，输入地址变化时需重新设置。
     */
    void setTensorAddress(const std::string &name, void *ptr);

    // ==================== 查询接口 ====================

    int getNumInputs() const;
    int getNumOutputs() const;
    std::string getInputName(int idx) const;
    std::string getOutputName(int idx) const;
    nvinfer1::Dims getInputShape(int idx) const;
    nvinfer1::Dims getOutputShape(int idx) const;
    nvinfer1::DataType getInputDtype(int idx) const;
    nvinfer1::DataType getOutputDtype(int idx) const;

    // ==================== 资源管理 ====================

    /** @brief 释放所有 GPU/TRT 资源 */
    void uninit();

    /** @brief 检查引擎是否就绪 */
    bool isReady() const { return engine_ != nullptr && context_ != nullptr; }

private:
    // TensorRT 核心对象
    TRTLogger logger_;
    nvinfer1::IRuntime *runtime_ = nullptr;
    nvinfer1::ICudaEngine *engine_ = nullptr;
    nvinfer1::IExecutionContext *context_ = nullptr;

    // 网络信息缓存
    int numInputs_ = 0;
    int numOutputs_ = 0;
    std::vector<std::string> inputNames_;
    std::vector<std::string> outputNames_;

    // 内部辅助
    bool initRuntime();
    void cacheTensorNames();
    bool hasDynamicShape() const;
};

#endif // TRT_INFER_HPP
