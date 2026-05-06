#!/bin/bash
# 最安全清理脚本 - 只清理构建文件

cd "$(dirname "$0")"

echo "=== 安全清理 ==="
echo "只删除构建文件和临时文件，保留所有源代码和脚本"

# 1. 构建目录
echo "1. 清理构建目录..."
rm -rf build 2>/dev/null || true
mkdir -p build

# 2. 各种build_前缀的目录
echo "2. 清理其他构建目录..."
for dir in build_*; do
    if [ -d "$dir" ]; then
        echo "   删除: $dir"
        rm -rf "$dir"
    fi
done

# 3. 临时测试文件
echo "3. 清理临时测试文件..."
rm -f test_* 2>/dev/null || true

# 4. 编译中间文件
echo "4. 清理编译中间文件..."
find . -name "*.o" -delete 2>/dev/null || true
find . -name "*.out" -delete 2>/dev/null || true

echo ""
echo "安全清理完成"
echo "当前目录:"
ls -la

echo ""
echo "重要文件状态:"
echo "  src/learn1.cpp: $(if [ -f "src/learn1.cpp" ]; then echo "✓ 存在"; else echo "✗ 缺失"; fi)"
echo "  CMakeLists.txt: $(if [ -f "CMakeLists.txt" ]; then echo "✓ 存在"; else echo "✗ 缺失"; fi)"
echo "  脚本文件: $(ls *.sh 2>/dev/null | wc -l) 个"
