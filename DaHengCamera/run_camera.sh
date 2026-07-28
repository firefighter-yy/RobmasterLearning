#!/bin/bash
# 大恒相机一键构建运行脚本
# 用法: ./run_camera.sh [clean|build|run|check|all|help]

set -e  # 遇到错误退出

WORKSPACE=$(cd "$(dirname "$0")" && pwd)
BUILD_DIR="$WORKSPACE/build"
EXECUTABLE="$BUILD_DIR/daheng_camera"

echo "========================================"
echo "大恒相机控制脚本"
echo "工作目录: $WORKSPACE"
echo "========================================"

# 检查依赖
check_dependencies() {
    echo "检查依赖..."
    
    # 检查g++
    if ! command -v g++ &> /dev/null; then
        echo "错误: 找不到g++编译器"
        exit 1
    fi
    
    # 检查cmake
    if ! command -v cmake &> /dev/null; then
        echo "错误: 找不到cmake"
        exit 1
    fi
    
    # 检查OpenCV
    if ! pkg-config --exists opencv4 2>/dev/null && ! pkg-config --exists opencv 2>/dev/null; then
        echo "警告: 可能未安装OpenCV或pkg-config找不到"
    fi
    
    echo "依赖检查完成"
}

# 清理
clean() {
    echo "清理构建文件..."
    rm -rf "$BUILD_DIR"/*
    rm -f frame_*.png frame_*.ppm *.log 2>/dev/null
    echo "清理完成"
}

# 构建
build() {
    echo "构建程序..."
    
    # 创建构建目录
    mkdir -p "$BUILD_DIR"
    cd "$BUILD_DIR"
    
    # 配置
    echo "配置CMake..."
    cmake .. 2>&1 | tee cmake.log
    
    if [ $? -ne 0 ]; then
        echo "CMake配置失败!"
        exit 1
    fi
    
    # 编译
    echo "编译程序..."
    make -j$(nproc) 2>&1 | tee make.log
    
    if [ $? -ne 0 ]; then
        echo "编译失败!"
        exit 1
    fi
    
    # 检查生成的可执行文件
    if [ ! -f "$EXECUTABLE" ]; then
        echo "错误: 可执行文件未生成"
        exit 1
    fi
    
    echo "✅ 构建成功: $EXECUTABLE"
    echo "文件大小: $(ls -lh "$EXECUTABLE" | awk '{print $5}')"
}

# 检查相机连接
check_camera() {
    echo "检查相机连接..."
    
    CAMERA_INFO=$(lsusb | grep -i "daheng\|2ba2")
    if [ -z "$CAMERA_INFO" ]; then
        echo "⚠️  警告: 未检测到大恒相机"
        echo "请检查:"
        echo "  1. 相机电源是否开启"
        echo "  2. USB3.0线是否连接"
        echo "  3. 相机指示灯是否为绿色"
        
        read -p "是否继续运行? (y/n): " -n 1 -r
        echo
        if [[ ! $REPLY =~ ^[Yy]$ ]]; then
            exit 1
        fi
    else
        echo "✅ 检测到相机:"
        echo "$CAMERA_INFO"
    fi
}

# 运行
run() {
    echo "运行相机程序..."
    echo "========================================"
    echo "控制说明:"
    echo "  ctrl+c    - 退出程序"
    echo "  S/s    - 保存当前帧"
    echo "  SPACE  - 暂停/继续"
    echo "========================================"
    
    # 设置库路径
    export LD_LIBRARY_PATH="$WORKSPACE/lib:$LD_LIBRARY_PATH"
    
    # 运行程序
    sudo "$EXECUTABLE"
    
    echo ""
    echo "程序执行完成"
    echo "生成的文件:"
    ls -la frame_*.png 2>/dev/null || echo "没有保存的图像文件"
}

# 显示帮助
show_help() {
    echo "用法: $0 [选项]"
    echo "选项:"
    echo "  clean       清理构建文件"
    echo "  build       构建程序"
    echo "  run         构建并运行程序"
    echo "  check       检查相机连接"
    echo "  all         清理、构建并运行 (默认)"
    echo "  help        显示此帮助"
}

# 主函数
main() {
    case "$1" in
        clean)
            check_dependencies
            clean
            ;;
        build)
            check_dependencies
            clean
            build
            ;;
        run)
            check_dependencies
            check_camera
            run
            ;;
        check)
            check_camera
            ;;
        help|--help|-h)
            show_help
            ;;
        all|"")
            check_dependencies
            clean
            build
            check_camera
            run
            ;;
        *)
            echo "错误: 未知选项 '$1'"
            show_help
            exit 1
            ;;
    esac
}

main "$1"