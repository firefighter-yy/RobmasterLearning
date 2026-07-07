"""
ONNX → TensorRT 引擎转换工具

从 model.py 导出的 ONNX 文件构建 TensorRT 引擎，
供 C++ demo 或其他推理框架使用。

用法:
    python onnx2engine.py [-h] [--onnx ONNX] [--engine ENGINE]
                          [--max-batch N] [--fp16] [--fp32]

示例:
    python onnx2engine.py                          # 默认路径，自动找 model/simple_model.onnx
    python onnx2engine.py --onnx ../model.onnx     # 指定 ONNX 路径
    python onnx2engine.py --fp32                    # 强制 FP32
"""

import argparse
import os
import time

try:
    import tensorrt as trt
except ImportError:
    print("[错误] 请安装 TensorRT Python 包: pip install tensorrt")
    exit(1)

TRT_LOGGER = trt.Logger(trt.Logger.WARNING)

# 默认路径（相对此脚本所在目录）
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
DEFAULT_ONNX   = os.path.join(SCRIPT_DIR, "model", "simple_model.onnx")
DEFAULT_ENGINE = os.path.join(SCRIPT_DIR, "model", "simple_model.engine")

# 网络参数（与 model.py 一致）
INPUT_C, INPUT_H, INPUT_W = 3, 64, 64


def build_engine(
    onnx_path: str,
    engine_path: str,
    max_batch: int = 8,
    use_fp16: bool = True,
) -> None:
    """
    读取 ONNX 文件，构建 TensorRT 引擎并序列化到磁盘。

    参数:
        onnx_path:   输入 ONNX 文件路径
        engine_path: 输出 .engine 文件路径
        max_batch:   最大 batch 数（用于优化 profile）
        use_fp16:    是否尝试启用 FP16
    """
    print(f"[INFO] ONNX:    {onnx_path}")
    print(f"[INFO] Engine:  {engine_path}")
    print(f"[INFO] MaxBatch: {max_batch}  FP16: {use_fp16}")

    if not os.path.exists(onnx_path):
        print(f"[错误] 找不到 ONNX 文件: {onnx_path}")
        print("       请先运行 python model.py 导出 ONNX。")
        exit(1)

    os.makedirs(os.path.dirname(engine_path) or ".", exist_ok=True)

    # ── Builder + Network ──────────────────────────────────
    builder = trt.Builder(TRT_LOGGER)
    network = builder.create_network(
        1 << int(trt.NetworkDefinitionCreationFlag.EXPLICIT_BATCH)
    )

    # ── ONNX Parser ────────────────────────────────────────
    parser = trt.OnnxParser(network, TRT_LOGGER)

    # TensorRT 解析 ONNX 时，如果权重存储在外部的 .data 文件中，
    # 它会根据当前工作目录查找。这里切换到 ONNX 文件所在目录。
    saved_cwd = os.getcwd()
    os.chdir(os.path.dirname(os.path.abspath(onnx_path)))
    with open(onnx_path, "rb") as f:
        parsed = parser.parse(f.read())
    os.chdir(saved_cwd)
    if not parsed:
            print("[错误] ONNX 解析失败:")
            for i in range(parser.num_errors):
                print(f"  {parser.get_error(i)}")
            exit(1)
    print(f"[INFO] ONNX 解析成功 ({network.num_inputs} 输入, {network.num_outputs} 输出)")

    # ── BuilderConfig ──────────────────────────────────────
    config = builder.create_builder_config()
    config.set_memory_pool_limit(trt.MemoryPoolType.WORKSPACE, 1 << 30)  # 1GB

    # ── FP16 / FP32 ────────────────────────────────────────
    if use_fp16 and builder.platform_has_fast_fp16:
        config.set_flag(trt.BuilderFlag.FP16)
        print("[INFO] 启用 FP16")
    else:
        print("[INFO] 使用 FP32")

    # ── 优化 Profile（动态 batch） ────────────────────────
    profile = builder.create_optimization_profile()
    profile.set_shape("input",
                      (1, INPUT_C, INPUT_H, INPUT_W),                 # MIN
                      (max_batch // 2, INPUT_C, INPUT_H, INPUT_W),    # OPT
                      (max_batch, INPUT_C, INPUT_H, INPUT_W))         # MAX
    config.add_optimization_profile(profile)
    print(f"[INFO] Profile: MIN(1,{INPUT_C},{INPUT_H},{INPUT_W})  "
          f"OPT({max_batch//2},...)  MAX({max_batch},...)")

    # ── 构建 + 序列化 ──────────────────────────────────────
    print("[INFO] 构建引擎...")
    t0 = time.time()
    serialized = builder.build_serialized_network(network, config)
    if serialized is None:
        print("[错误] 引擎构建失败！请检查模型和参数。")
        exit(1)
    print(f"[INFO] 构建完成，耗时 {time.time() - t0:.1f}s")

    with open(engine_path, "wb") as f:
        f.write(serialized)
    print(f"[INFO] 引擎已保存: {engine_path}")
    print(f"       ({os.path.getsize(engine_path) / 1024 / 1024:.1f} MB)")

    # ── 清理 ──────────────────────────────────────────────
    del serialized, config, parser, network, builder
    print("[INFO] 完成！")


def main():
    parser = argparse.ArgumentParser(description="ONNX → TensorRT 引擎转换")
    parser.add_argument("--onnx", default=DEFAULT_ONNX,
                        help=f"输入 ONNX 路径（默认: {DEFAULT_ONNX}）")
    parser.add_argument("--engine", default=DEFAULT_ENGINE,
                        help=f"输出 .engine 路径（默认: {DEFAULT_ENGINE}）")
    parser.add_argument("--max-batch", type=int, default=8,
                        help="最大 batch 数（默认: 8）")
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--fp16", action="store_true", default=True,
                       help="启用 FP16（默认）")
    group.add_argument("--fp32", action="store_false", dest="fp16",
                       help="强制使用 FP32")

    args = parser.parse_args()
    build_engine(args.onnx, args.engine, args.max_batch, args.fp16)


if __name__ == "__main__":
    main()
