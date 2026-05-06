cmake_minimum_required(VERSION 3.16)
project(your_project)

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找 ROS 2 包
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)

# 添加可执行文件
add_executable(learn1_node src/learn1.cpp)
target_include_directories(learn1_node PUBLIC
    ${rclcpp_INCLUDE_DIRS}
)
target_link_libraries(learn1_node
    ${rclcpp_LIBRARIES}
)

# 安装和测试指令
install(TARGETS learn1_node
    DESTINATION lib/${PROJECT_NAME}
)

ament_package()