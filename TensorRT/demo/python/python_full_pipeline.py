"""
TensorRT 10.x 完整推理流水线 Demo
=================================

依赖安装：
    pip install torch tensorrt

使用一个简单的 3 层神经网络（Conv → Conv → FC），聚焦 TensorRT 流程本身。

流程：
     ONNX 模型 →  引擎构建 →  运行时准备 →  执行推理 →  后处理

对应学习笔记：TensorRT/学习.md
创建时间：2026.07.05
TensorRT 版本：10.16.1
"""

import os
import sys
import time
import numpy as np
from typing import Tuple, List

# 将 demo/ 目录加入 import 路径，以便引入 model.py
# 无论从 demo/ 还是 demo/python/ 运行都能正确导入
_demo_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
if _demo_dir not in sys.path:
    sys.path.insert(0, _demo_dir)

try:
    import torch
    import torch.nn as nn
    import torch.onnx
except ImportError:
    print("[错误] 请安装 PyTorch: pip install torch")
    exit(1)

try:
    import tensorrt as trt
except ImportError:
    print("[错误] 请安装 TensorRT Python 包")
    print("       建议: pip install tensorrt")
    print("       或系统源: sudo apt install python3-libnvinfer")
    exit(1)

# 导入 3 层网络模型
from model import Simple3LayerNet, export_onnx, MODEL_DIR, INPUT_C, INPUT_H, INPUT_W, NUM_CLASSES

TRT_LOGGER = trt.Logger(trt.Logger.WARNING)

# ONNX 和 engine 文件统一存到 model/ 目录下
ONNX_PATH = os.path.join(MODEL_DIR, "simple_model.onnx")
ENGINE_PATH = os.path.join(MODEL_DIR, "simple_model.engine")


# ============================================================
# 第一步：模型准备 — 导出 ONNX
# ============================================================
def prepare_model():
    """
    创建 3 层网络 → 导出 ONNX（动态 batch）。
    模型定义见 model.py。
    """
    print("\n" + "=" * 60)
    print("第一步：模型准备 — PyTorch → ONNX")
    print("=" * 60)
    export_onnx(ONNX_PATH)
    print("[INFO] 可继续第二步：引擎构建")


# ============================================================
# 第二步：构建 TensorRT 引擎
# ============================================================
def build_engine(
    onnx_path: str = ONNX_PATH,
    engine_path: str = ENGINE_PATH,
    max_batch: int = 8,
    use_fp16: bool = True,
) -> trt.ICudaEngine:
    """
    ONNX → TensorRT 引擎（含序列化到文件）。

    学习.md 对应章节：「引擎构建」
              涉及 API: Builder, Network, OnnxParser, BuilderConfig,
                       OptimizationProfile, build_serialized_network
    """
    print("\n" + "=" * 60)
    print("第二步：引擎构建 — ONNX → TensorRT Engine")
    print("=" * 60)

    # ── 2.1 Builder + Network ──────────────────────────────
    builder = trt.Builder(TRT_LOGGER)
    network = builder.create_network(
        1 << int(trt.NetworkDefinitionCreationFlag.EXPLICIT_BATCH)
        # EXPLICIT_BATCH: 10.x 强制，batch 维度显式处理
    )

    # ── 2.2 ONNX Parser ────────────────────────────────────
    parser = trt.OnnxParser(network, TRT_LOGGER)
    with open(onnx_path, "rb") as f:
        if not parser.parse(f.read()):
            print("[ERROR] ONNX 解析失败:")
            for i in range(parser.num_errors):
                print(f"  {parser.get_error(i)}")
            raise RuntimeError("ONNX parse failed")
    print(f"[INFO] ONNX 解析成功 ({network.num_inputs} 输入, {network.num_outputs} 输出)")

    # ── 2.3 BuilderConfig ──────────────────────────────────
    config = builder.create_builder_config()
    config.set_memory_pool_limit(trt.MemoryPoolType.WORKSPACE, 1 << 30)  # 1GB

    # ── 2.4 FP16 ────────────────────────────────────────────
    if use_fp16 and builder.platform_has_fast_fp16:
        config.set_flag(trt.BuilderFlag.FP16)
        print("[INFO] 启用 FP16")
    else:
        print("[INFO] 使用 FP32")

    # ── 2.5 优化配置文件（动态 batch 必需） ────────────────
    profile = builder.create_optimization_profile()
    profile.set_shape("input",
                      (1, INPUT_C, INPUT_H, INPUT_W),                    # MIN
                      (max_batch // 2, INPUT_C, INPUT_H, INPUT_W),       # OPT
                      (max_batch, INPUT_C, INPUT_H, INPUT_W))            # MAX
    config.add_optimization_profile(profile)
    print(f"[INFO] Profile: MIN=(1,{INPUT_C},{INPUT_H},{INPUT_W})  "
          f"OPT=({max_batch//2},...)  MAX=({max_batch},...)")

    # ── 2.6 构建并序列化 ──────────────────────────────────
    print("[INFO] 构建引擎（几秒内完成）...")
    t0 = time.time()
    serialized = builder.build_serialized_network(network, config)
    if serialized is None:
        raise RuntimeError("引擎构建失败！")
    print(f"[INFO] 引擎构建完成，耗时 {time.time() - t0:.1f}s")

    with open(engine_path, "wb") as f:
        f.write(serialized)
    print(f"[INFO] 引擎已保存: {engine_path} "
          f"({os.path.getsize(engine_path) / 1024 / 1024:.1f} MB)")

    del builder, config, parser, network, serialized

    # ── 2.7 反序列化 ──────────────────────────────────────
    runtime = trt.Runtime(TRT_LOGGER)
    with open(engine_path, "rb") as f:
        engine = runtime.deserialize_cuda_engine(f.read())
    print("[INFO] 引擎反序列化完成")
    return engine


# ============================================================
# 第三步：推理上下文 + GPU 内存绑定
# ============================================================
def setup_inference(
    engine: trt.ICudaEngine,
    batch_size: int = 1,
) -> Tuple[trt.IExecutionContext, dict, torch.cuda.Stream]:
    """
    创建 ExecutionContext，分配 GPU 缓冲区，绑定张量地址。

    学习.md 对应章节：「运行时准备」
              涉及 API: create_execution_context, set_tensor_address
    """
    print("\n" + "=" * 60)
    print("第三步：设置推理上下文 + GPU 内存绑定")
    print("=" * 60)

    context = engine.create_execution_context()
    bindings = {}

    for i in range(engine.num_io_tensors):
        name = engine.get_tensor_name(i)
        dtype = trt.nptype(engine.get_tensor_dtype(name))
        mode = engine.get_tensor_mode(name)

        if mode == trt.TensorIOMode.INPUT:
            shape = (batch_size, INPUT_C, INPUT_H, INPUT_W)
            context.set_input_shape(name, shape)
        else:
            shape = tuple(context.get_tensor_shape(name))

        torch_dtype = torch.from_numpy(np.empty((), dtype=dtype)).dtype
        tensor = torch.empty(shape, dtype=torch_dtype, device="cuda")
        bindings[name] = tensor
        context.set_tensor_address(name, tensor.data_ptr())

        print(f"[INFO]   {mode.name:10s} {name:20s} "
              f"shape={str(shape):30s} ptr=0x{tensor.data_ptr():x}")

    stream = torch.cuda.default_stream()
    print("[INFO] CUDA Stream 就绪")
    return context, bindings, stream


# ============================================================
# 第四步：执行推理
# ============================================================
def run_inference(
    context: trt.IExecutionContext,
    bindings: dict,
    stream: torch.cuda.Stream,
    input_tensor: torch.Tensor,
    output_name: str = "output",
    warmup: int = 10,
    iters: int = 100,
) -> torch.Tensor:
    """
    执行推理（含 warmup + benchmark）。

    学习.md 对应章节：「执行推理」
              涉及 API: execute_async_v3, set_input_shape（动态）
    """
    print("\n" + "=" * 60)
    print("第四步：执行推理")
    print("=" * 60)

    input_name = "input"

    # ── 动态 shape：如果输入尺寸变化则重新绑定 ────────────
    cur_shape = tuple(context.get_tensor_shape(input_name))
    if input_tensor.shape != cur_shape:
        print(f"[INFO] 输入形状变化: {cur_shape} → {input_tensor.shape}")
        context.set_input_shape(input_name, input_tensor.shape)
        for j in range(context.engine.num_io_tensors):
            nm = context.engine.get_tensor_name(j)
            mode = context.engine.get_tensor_mode(nm)
            new_shape = tuple(context.get_tensor_shape(nm))
            bindings[nm] = torch.empty(new_shape, dtype=bindings[nm].dtype,
                                       device="cuda")
            context.set_tensor_address(nm, bindings[nm].data_ptr())

    # ── 拷贝输入数据到绑定缓冲区 ──────────────────────────
    bindings[input_name].copy_(input_tensor)

    # ── Warmup ──────────────────────────────────────────────
    print(f"[INFO] Warmup ({warmup} 次)...")
    for _ in range(warmup):
        context.execute_async_v3(stream.cuda_stream)
    stream.synchronize()

    # ── Benchmark ──────────────────────────────────────────
    print(f"[INFO] Benchmark ({iters} 次)...")
    t0 = time.time()
    for _ in range(iters):
        context.execute_async_v3(stream.cuda_stream)
    stream.synchronize()
    elapsed = time.time() - t0

    avg_ms = elapsed / iters * 1000
    print(f"[INFO] 平均: {avg_ms:.2f} ms  |  FPS: {1000 / avg_ms:.1f}")

    return bindings[output_name]


# ============================================================
# 后处理：找出 top-k 分类结果
# ============================================================
def postprocess(output: torch.Tensor, topk: int = 5) -> List[Tuple[int, float]]:
    """Softmax → Top-K"""
    prob = torch.softmax(output[0], dim=0)
    values, indices = torch.topk(prob, topk)
    return [(int(indices[i]), float(values[i])) for i in range(topk)]


# ============================================================
# 主函数
# ============================================================
def main():
    print("=" * 60)
    print("  TensorRT 10.x 完整推理流水线 Demo")
    print("  模型: model.py — 3 层卷积网络 (Conv → Conv → FC)")
    print("  输入: (batch, 3, 64, 64)  →  (batch, 10)")
    print("=" * 60)

    MAX_BATCH = 8

    # ── ① 模型准备 ────────────────────────────────────────
    if not os.path.exists(ONNX_PATH) and not os.path.exists(ENGINE_PATH):
        prepare_model()

    # ── ② 引擎构建 ────────────────────────────────────────
    if not os.path.exists(ENGINE_PATH):
        engine = build_engine(max_batch=MAX_BATCH, use_fp16=True)
    else:
        print(f"\n[INFO] 使用已有引擎: {ENGINE_PATH}")
        runtime = trt.Runtime(TRT_LOGGER)
        with open(ENGINE_PATH, "rb") as f:
            engine = runtime.deserialize_cuda_engine(f.read())

    # ── ③ 设置推理上下文 ──────────────────────────────────
    context, bindings, stream = setup_inference(engine, batch_size=1)

    # ── 准备随机输入 ──────────────────────────────────────
    input_tensor = torch.randn(1, INPUT_C, INPUT_H, INPUT_W, device="cuda")

    # ── ④-⑤ 推理 + 后处理 ────────────────────────────────
    output = run_inference(context, bindings, stream, input_tensor)
    results = postprocess(output, topk=5)
    print(f"\n[INFO] Top-5 结果: {[(cid, round(c, 4)) for cid, c in results]}")

    # ── 动态 Shape 演示 ────────────────────────────────────
    print(f"\n{'=' * 60}")
    print("[演示] 动态 batch: batch_size = 1 → 4")
    print("=" * 60)
    batched_input = torch.cat([input_tensor] * 4, dim=0)
    batched_output = run_inference(context, bindings, stream, batched_input,
                                   warmup=5, iters=20)
    print(f"[INFO] 动态 Shape 成功，输出形状: {tuple(batched_output.shape)}")

    # ── 清理 ──────────────────────────────────────────────
    del context, engine, stream
    print(f"\n{'=' * 60}")
    print("  全部流程完成！✓")
    print("=" * 60)


if __name__ == "__main__":
    main()
