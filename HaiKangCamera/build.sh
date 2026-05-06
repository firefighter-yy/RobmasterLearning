#!/bin/bash
cd "$(dirname "$0")"

echo "=== 海康相机项目编译 ==="
echo "1. 清理旧构建..."
rm -rf build
mkdir -p build

echo "2. 配置CMake..."
cd build
cmake ..

echo "3. 编译..."
make -j$(nproc)

if [ -f "bin/learn1" ]; then
    echo ""
    echo "✅ 编译成功！"
    echo "可执行文件: $(pwd)/bin/learn1"
    echo ""
    echo "运行命令:"
    echo "  ./run.sh"
else
    echo "❌ 编译失败"
    exit 1
fi
