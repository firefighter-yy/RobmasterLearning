#!/bin/bash
cd "$(dirname "$0")"

echo "=== 相机连接测试 ==="

if [ ! -f "build/bin/learn1" ]; then
    echo "请先运行: ./build.sh"
    exit 1
fi

echo "运行相机检测..."
LD_LIBRARY_PATH=/opt/MVS/lib/64:$LD_LIBRARY_PATH ./build/bin/learn1 2>&1 | head -10

echo ""
echo "=== 结果说明 ==="
echo "如果看到'未找到相机设备': SDK正常，但未检测到相机"
echo "如果看到其他错误: 请检查环境和连接"
