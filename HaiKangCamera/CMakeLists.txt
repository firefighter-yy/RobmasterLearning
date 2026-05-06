cmake_minimum_required(VERSION 3.10)
project(HaiKangCamera)

set(CMAKE_CXX_STANDARD 11)

# 输出目录
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# 查找OpenCV
find_package(OpenCV REQUIRED)

# 包含目录
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}      # 当前目录（用于#include "include/xxx.h"）
    ${OpenCV_INCLUDE_DIRS}
    /opt/MVS/include                 # 海康SDK
)

# 添加可执行文件
add_executable(learn1 src/learn1.cpp)

# 链接库
target_link_libraries(learn1
    ${OpenCV_LIBS}
    MvCameraControl
)

# 库路径
target_link_directories(learn1 PRIVATE /opt/MVS/lib/64)

# 运行时库路径
set_target_properties(learn1 PROPERTIES
    BUILD_RPATH "/opt/MVS/lib/64"
)
