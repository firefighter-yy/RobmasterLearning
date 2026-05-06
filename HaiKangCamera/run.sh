#!/bin/bash
cd "$(dirname "$0")"

if [ ! -f "build/bin/learn1" ]; then
    echo "错误: 未找到可执行文件"
    echo "请先运行: ./build.sh"
    exit 1
fi

echo "运行海康相机程序..."
echo "按 'q' 或 ESC 退出，按 's' 保存当前帧"
echo "=========================="

# 设置库路径并运行
LD_LIBRARY_PATH=/opt/MVS/lib/64:$LD_LIBRARY_PATH ./build/bin/learn1

echo "=========================="
echo "程序结束"
