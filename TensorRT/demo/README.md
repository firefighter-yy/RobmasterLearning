# TensorRT Demo

本目录存放 TensorRT 10.x 的配套学习 demo，与 `TensorRT/学习.md` 配合使用。

## 目录结构

```
demo/
├── README.md
├── model.py                        # 3 层神经网络定义
├── onnx2engine.py                  # ONNX → TensorRT 引擎转换（供 C++ 使用）
├── model/                          # 存放生成的 .onnx 和 .engine 文件
├── python/
│   └── python_full_pipeline.py     # Python 全流程推理演示
└── cpp/
    ├── CMakeLists.txt              # CMake 构建
    ├── include/TRTInfer.hpp        # TensorRT 推理封装（头文件）
    └── src/
        ├── TRTInfer.cpp            # 封装实现
        └── main.cpp                # 使用示例 + benchmark
```

## 模型说明

3 层卷积神经网络（定义在 `model.py`）：

```
Conv2d(3→16, 3×3) → ReLU → MaxPool(2×2)    ← 第 1 层
Conv2d(16→32, 3×3) → ReLU → MaxPool(2×2)   ← 第 2 层
Linear(32×16×16 → 10)                        ← 第 3 层

输入: (batch, 3, 64, 64)
输出: (batch, 10) — 分类 logits
```

## 快速开始

### Python 全流程

```bash
cd TensorRT/demo/python
python python_full_pipeline.py
```

自动依次执行：导出 ONNX → 构建 TensorRT 引擎 → 推理 benchmark → 动态 batch 演示。

### C++ demo

```bash
# 1. 生成模型文件
cd TensorRT/demo
python model.py                    # 导出 ONNX  →  model/simple_model.onnx
python onnx2engine.py              # ONNX → Engine  →  model/simple_model.engine

# 2. 编译并运行 C++ demo
cd cpp
mkdir build && cd build
cmake .. && make -j
./bin/tensorrt_demo
```

>  编译失败？  若 `cmake ..` 找不到 TensorRT 库，请先确认 TensorRT 的实际安装位置：
> ```bash
> # 查找 TensorRT 库的实际路径
> ldconfig -p | grep nvinfer
> dpkg -L tensorrt-dev 2>/dev/null | grep lib
> ```
> 找到后，直接编辑 `CMakeLists.txt`，在 `find_library` 的 `PATHS` 中硬编码正确路径：
> ```cmake
> # 例如实际安装在 /usr/lib/aarch64-linux-gnu 或 /usr/local/tensorrt/lib
> find_library(NVINFER_LIB nvinfer PATHS /usr/lib/aarch64-linux-gnu)
> find_library(NVONNX_LIB nvonnxparser PATHS /usr/lib/aarch64-linux-gnu)
> ```

### 单独导出模型

```bash
cd TensorRT/demo
python model.py
```

生成 `model/simple_model.onnx`。

## 对应关系

| 学习.md 章节 | Python demo 函数 | C++ 封装方法 | 独立转换工具 |
|---|---|---|---|
| 模型准备 | `export_onnx()` | 前置 Python 导出 ONNX | `python model.py` |
| 引擎构建 | `build_engine()` | `TRTInfer::buildEngine()` | `python onnx2engine.py` |
| 运行时准备 | `setup_inference()` | `TRTInfer::loadEngine()` |
| 执行推理 | `run_inference()` | `TRTInfer::infer()` |
| 动态 Shape | 通过 `set_input_shape` | `TRTInfer::setInputShape()` |
