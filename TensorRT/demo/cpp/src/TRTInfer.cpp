#include "../include/TRTInfer.hpp"
#include <fstream>
#include <numeric>
#include <algorithm>

// ======================== 构造 / 析构 ========================

TRTInfer::TRTInfer() {}

TRTInfer::~TRTInfer() {
    uninit();
}

// ======================== 引擎构建 ========================

bool TRTInfer::buildEngine(const std::string &onnxPath,
                            const std::string &enginePath,
                            int maxBatch,
                            int width,
                            int height,
                            bool useFP16) {
    // ── 1. 检查 ONNX 文件存在 ──────────────────────────
    std::ifstream onnxFile(onnxPath, std::ios::binary | std::ios::ate);
    if (!onnxFile.good()) {
        std::cerr << "[ERROR] ONNX 文件不存在: " << onnxPath << std::endl;
        return false;
    }
    onnxFile.close();

    // ── 2. 创建 Builder ────────────────────────────────
    auto builder = std::unique_ptr<nvinfer1::IBuilder>(
        nvinfer1::createInferBuilder(logger_));
    if (!builder) {
        std::cerr << "[ERROR] 创建 Builder 失败" << std::endl;
        return false;
    }

    // ── 3. 创建 Network（EXPLICIT_BATCH 是 10.x 强制要求）─
    const auto explicitBatch =
        1U << static_cast<uint32_t>(nvinfer1::NetworkDefinitionCreationFlag::kEXPLICIT_BATCH);
    auto network = std::unique_ptr<nvinfer1::INetworkDefinition>(
        builder->createNetworkV2(explicitBatch));
    if (!network) {
        std::cerr << "[ERROR] 创建 Network 失败" << std::endl;
        return false;
    }

    // ── 4. ONNX Parser ──────────────────────────────────
    auto parser = std::unique_ptr<nvonnxparser::IParser>(
        nvonnxparser::createParser(*network, logger_));
    if (!parser->parseFromFile(onnxPath.c_str(),
                               static_cast<int>(nvinfer1::ILogger::Severity::kWARNING))) {
        std::cerr << "[ERROR] ONNX 解析失败" << std::endl;
        return false;
    }
    std::cout << "[INFO] ONNX 解析成功" << std::endl;

    // ── 5. 创建 BuilderConfig ──────────────────────────
    auto config = std::unique_ptr<nvinfer1::IBuilderConfig>(
        builder->createBuilderConfig());
    if (!config) {
        std::cerr << "[ERROR] 创建 BuilderConfig 失败" << std::endl;
        return false;
    }

    // 工作空间（1GB）
    config->setMemoryPoolLimit(nvinfer1::MemoryPoolType::kWORKSPACE, 1ULL << 30);

    // ── 6. FP16 ─────────────────────────────────────────
    if (useFP16 && builder->platformHasFastFp16()) {
        config->setFlag(nvinfer1::BuilderFlag::kFP16);
        std::cout << "[INFO] 启用 FP16" << std::endl;
    } else {
        std::cout << "[INFO] 使用 FP32" << std::endl;
    }

    // ── 7. 优化配置文件（动态 batch） ────────────────────
    // 找到第一个输入张量，为其设置动态 shape 范围
    auto input = network->getInput(0);
    if (input->getDimensions().nbDims >= 4) {
        // 检查是否是动态的（batch 维度为 -1）
        auto dims = input->getDimensions();
        if (dims.d[0] == -1) {
            auto profile = builder->createOptimizationProfile();
            nvinfer1::Dims minDims = dims, optDims = dims, maxDims = dims;
            // 假设形状为 (batch, channels, height, width)
            minDims.d[0] = 1;
            optDims.d[0] = std::max(1, maxBatch / 2);
            maxDims.d[0] = maxBatch;
            // 如果 height/width 也是动态的，设为固定值
            if (dims.d[2] == -1) minDims.d[2] = height;
            if (dims.d[3] == -1) minDims.d[3] = width;
            if (dims.d[2] == -1) optDims.d[2] = height;
            if (dims.d[3] == -1) optDims.d[3] = width;
            if (dims.d[2] == -1) maxDims.d[2] = height;
            if (dims.d[3] == -1) maxDims.d[3] = width;

            profile->setDimensions(input->getName(),
                                   nvinfer1::OptProfileSelector::kMIN, minDims);
            profile->setDimensions(input->getName(),
                                   nvinfer1::OptProfileSelector::kOPT, optDims);
            profile->setDimensions(input->getName(),
                                   nvinfer1::OptProfileSelector::kMAX, maxDims);
            config->addOptimizationProfile(profile);
            std::cout << "[INFO] 设置动态 shape profile" << std::endl;
        }
    }

    // ── 8. 构建序列化引擎 ──────────────────────────────
    std::cout << "[INFO] 开始构建引擎（可能需要几分钟）..." << std::endl;
    struct SerializedDeleter {
        void operator()(nvinfer1::IHostMemory *p) { if (p) delete p; }
    };
    std::unique_ptr<nvinfer1::IHostMemory, SerializedDeleter> serialized(
        builder->buildSerializedNetwork(*network, *config));
    if (!serialized) {
        std::cerr << "[ERROR] 引擎构建失败" << std::endl;
        return false;
    }
    std::cout << "[INFO] 引擎构建完成" << std::endl;

    // ── 9. 保存到文件 ───────────────────────────────────
    if (!enginePath.empty()) {
        std::ofstream outFile(enginePath, std::ios::binary);
        if (!outFile) {
            std::cerr << "[ERROR] 无法写入引擎文件: " << enginePath << std::endl;
            return false;
        }
        outFile.write(static_cast<const char *>(serialized->data()),
                      serialized->size());
        outFile.close();
        float sizeMB = static_cast<float>(serialized->size()) / (1024.0f * 1024.0f);
        std::cout << "[INFO] 引擎已保存: " << enginePath
                  << " (" << sizeMB << " MB)" << std::endl;
    }

    // ── 10. 反序列化得到可执行引擎 ──────────────────────
    if (!initRuntime()) return false;
    engine_ = runtime_->deserializeCudaEngine(serialized->data(),
                                               serialized->size());
    if (!engine_) {
        std::cerr << "[ERROR] 引擎反序列化失败" << std::endl;
        return false;
    }

    // ── 11. 创建执行上下文 ──────────────────────────────
    context_ = engine_->createExecutionContext();
    if (!context_) {
        std::cerr << "[ERROR] 创建 ExecutionContext 失败" << std::endl;
        return false;
    }

    cacheTensorNames();
    std::cout << "[INFO] 引擎就绪，输入: " << numInputs_
              << " 输出: " << numOutputs_ << std::endl;
    return true;
}

// ======================== 加载引擎 ========================

bool TRTInfer::loadEngine(const std::string &enginePath) {
    // ── 1. 读取引擎文件 ────────────────────────────────
    std::ifstream file(enginePath, std::ios::binary | std::ios::ate);
    if (!file.good()) {
        std::cerr << "[ERROR] 引擎文件不存在: " << enginePath << std::endl;
        return false;
    }
    size_t size = file.tellg();
    file.seekg(0, std::ios::beg);

    std::vector<uint8_t> buffer(size);
    file.read(reinterpret_cast<char *>(buffer.data()), size);
    file.close();

    std::cout << "[INFO] 读取引擎文件: " << enginePath
              << " (" << size / (1024.0f * 1024.0f) << " MB)" << std::endl;

    // ── 2. 初始化 Runtime ───────────────────────────────
    if (!initRuntime()) return false;

    // ── 3. 反序列化引擎 ──────────────────────────────────
    engine_ = runtime_->deserializeCudaEngine(buffer.data(), size);
    if (!engine_) {
        std::cerr << "[ERROR] 反序列化引擎失败" << std::endl;
        return false;
    }

    // ── 4. 创建执行上下文 ────────────────────────────────
    context_ = engine_->createExecutionContext();
    if (!context_) {
        std::cerr << "[ERROR] 创建 ExecutionContext 失败" << std::endl;
        return false;
    }

    cacheTensorNames();
    std::cout << "[INFO] 引擎加载成功，输入: " << numInputs_
              << " 输出: " << numOutputs_ << std::endl;
    return true;
}

// ======================== 推理 ========================

bool TRTInfer::infer(const std::vector<float *> &inputs,
                      const std::vector<float *> &outputs,
                      cudaStream_t stream) {
    if (!isReady()) {
        std::cerr << "[ERROR] 引擎未就绪" << std::endl;
        return false;
    }

    // 通过 setTensorAddress 绑定输入输出
    // inputs 和 outputs 按引擎的 I/O 顺序排列
    for (int i = 0; i < numInputs_; ++i) {
        context_->setTensorAddress(inputNames_[i].c_str(), inputs[i]);
    }
    for (int i = 0; i < numOutputs_; ++i) {
        context_->setTensorAddress(outputNames_[i].c_str(), outputs[i]);
    }

    // 执行异步推理
    if (!context_->enqueueV3(stream)) {
        std::cerr << "[ERROR] 推理失败" << std::endl;
        return false;
    }
    return true;
}

// ======================== 动态 Shape ========================

void TRTInfer::setInputShape(const std::string &name, const nvinfer1::Dims &dims) {
    if (context_) {
        context_->setInputShape(name.c_str(), dims);
    }
}

void TRTInfer::setTensorAddress(const std::string &name, void *ptr) {
    if (context_) {
        context_->setTensorAddress(name.c_str(), ptr);
    }
}

// ======================== 查询 ========================

int TRTInfer::getNumInputs() const { return numInputs_; }
int TRTInfer::getNumOutputs() const { return numOutputs_; }

std::string TRTInfer::getInputName(int idx) const {
    if (idx >= 0 && idx < numInputs_) return inputNames_[idx];
    return "";
}

std::string TRTInfer::getOutputName(int idx) const {
    if (idx >= 0 && idx < numOutputs_) return outputNames_[idx];
    return "";
}

nvinfer1::Dims TRTInfer::getInputShape(int idx) const {
    if (engine_ && idx >= 0 && idx < numInputs_) {
        return engine_->getTensorShape(inputNames_[idx].c_str());
    }
    return nvinfer1::Dims{};
}

nvinfer1::Dims TRTInfer::getOutputShape(int idx) const {
    if (engine_ && idx >= 0 && idx < numOutputs_) {
        return engine_->getTensorShape(outputNames_[idx].c_str());
    }
    return nvinfer1::Dims{};
}

nvinfer1::DataType TRTInfer::getInputDtype(int idx) const {
    if (engine_ && idx >= 0 && idx < numInputs_)
        return engine_->getTensorDataType(inputNames_[idx].c_str());
    return nvinfer1::DataType::kFLOAT;
}

nvinfer1::DataType TRTInfer::getOutputDtype(int idx) const {
    if (engine_ && idx >= 0 && idx < numOutputs_)
        return engine_->getTensorDataType(outputNames_[idx].c_str());
    return nvinfer1::DataType::kFLOAT;
}

// ======================== 资源管理 ========================

void TRTInfer::uninit() {
    delete context_;
    delete engine_;
    delete runtime_;
    context_ = nullptr;
    engine_ = nullptr;
    runtime_ = nullptr;
    numInputs_ = 0;
    numOutputs_ = 0;
    inputNames_.clear();
    outputNames_.clear();
}

// ======================== 内部辅助 ========================

bool TRTInfer::initRuntime() {
    if (!runtime_) {
        runtime_ = nvinfer1::createInferRuntime(logger_);
        if (!runtime_) {
            std::cerr << "[ERROR] 创建 Runtime 失败" << std::endl;
            return false;
        }
    }
    return true;
}

void TRTInfer::cacheTensorNames() {
    inputNames_.clear();
    outputNames_.clear();
    numInputs_ = engine_->getNbIOTensors();
    numOutputs_ = 0;

    for (int i = 0; i < engine_->getNbIOTensors(); ++i) {
        const char *name = engine_->getIOTensorName(i);
        auto mode = engine_->getTensorIOMode(name);
        if (mode == nvinfer1::TensorIOMode::kINPUT) {
            inputNames_.push_back(name);
        } else {
            outputNames_.push_back(name);
            numOutputs_++;
        }
    }
    numInputs_ = static_cast<int>(inputNames_.size());
}

bool TRTInfer::hasDynamicShape() const {
    if (!engine_) return false;
    for (const auto &name : inputNames_) {
        auto dims = engine_->getTensorShape(name.c_str());
        for (int d = 0; d < dims.nbDims; ++d) {
            if (dims.d[d] == -1) return true;
        }
    }
    return false;
}
