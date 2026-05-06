cmake_minimum_required(VERSION 3.10)
project(DahengCamera)

set(CMAKE_CXX_STANDARD 11)

# 使用SDK原始路径(需要自己寻找SDK的原始地址)
set(DAHENG_SDK_PATH "/home/firefighter-yy/Galaxy_Linux-x86_Gige-U3_32bits-64bits_2.4.2507.9231/Galaxy_camera")

find_package(OpenCV REQUIRED)

add_executable(daheng_camera src/learn1_opencv.cpp)

include_directories(${OpenCV_INCLUDE_DIRS} ${DAHENG_SDK_PATH}/inc)

# 链接到SDK原始库
target_link_libraries(daheng_camera 
    ${OpenCV_LIBS}
    ${DAHENG_SDK_PATH}/lib/x86_64/libgxiapi.so
    ${DAHENG_SDK_PATH}/lib/x86_64/liblog4cplus_gx.so
    pthread
)

# 设置运行时库路径
set_target_properties(daheng_camera PROPERTIES
    INSTALL_RPATH "${DAHENG_SDK_PATH}/lib/x86_64"
    BUILD_WITH_INSTALL_RPATH TRUE
)
