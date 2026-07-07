"""
简单的 3 层神经网络，供 TensorRT demo 使用。

网络结构：
    Conv2d(3→16) → ReLU → MaxPool(2×2)    ← 第 1 层
    Conv2d(16→32) → ReLU → MaxPool(2×2)   ← 第 2 层
    Linear(32×16×16 → 10)                  ← 第 3 层

输入: (batch, 3, 64, 64)
输出: (batch, 10)  — 分类 logits
"""

import os
import torch
import torch.nn as nn
import torch.onnx

# 网络参数
INPUT_C, INPUT_H, INPUT_W = 3, 64, 64
NUM_CLASSES = 10

# 输出目录
MODEL_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "model")


class Simple3LayerNet(nn.Module):
    """3 层卷积神经网络，适合快速演示 TensorRT 推理流程。"""
    def __init__(self, num_classes: int = NUM_CLASSES):
        super().__init__()
        self.conv1 = nn.Conv2d(3, 16, kernel_size=3, padding=1)
        self.conv2 = nn.Conv2d(16, 32, kernel_size=3, padding=1)
        self.fc = nn.Linear(32 * 16 * 16, num_classes)

    def forward(self, x):
        x = torch.relu(self.conv1(x))
        x = torch.max_pool2d(x, 2)
        x = torch.relu(self.conv2(x))
        x = torch.max_pool2d(x, 2)
        x = x.view(x.size(0), -1)
        x = self.fc(x)
        return x


def export_onnx(onnx_path: str = None,
                input_shape=(INPUT_C, INPUT_H, INPUT_W)) -> nn.Module:
    """
    创建 3 层网络并导出 ONNX

    参数:
        onnx_path:  输出 ONNX 文件路径（默认 model/simple_model.onnx）
        input_shape: (C, H, W)

    返回:
        PyTorch 模型
    """
    if onnx_path is None:
        os.makedirs(MODEL_DIR, exist_ok=True)
        onnx_path = os.path.join(MODEL_DIR, "simple_model.onnx")

    model = Simple3LayerNet(NUM_CLASSES)
    model.eval().cuda()
    print(f"[INFO] 模型参数量: {sum(p.numel() for p in model.parameters()):,}")

    dummy = torch.randn(1, *input_shape, device="cuda")
    torch.onnx.export(
        model,
        dummy,
        onnx_path,
        input_names=["input"],
        output_names=["output"],
        dynamic_axes={
            "input":  {0: "batch_size"},
            "output": {0: "batch_size"},
        },
        opset_version=17,
        do_constant_folding=True,
        export_params=True,
    )
    print(f"[INFO] ONNX 导出完成: {onnx_path}")
    return model


if __name__ == "__main__":
    # 独立运行：直接导出 ONNX
    export_onnx()
    print(f"[INFO] 模型就绪，文件在 {MODEL_DIR}/ 目录下")
