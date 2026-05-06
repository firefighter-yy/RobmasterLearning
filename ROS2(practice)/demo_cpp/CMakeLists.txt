cmake_minimum_required(VERSION 3.16)
project(demo_cpp)

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找 ROS 2 包
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)

# 添加可执行文件
add_executable(cpp_node src/cpp_node.cpp)
add_executable(person_node src/person_node.cpp)
add_executable(learn_auto src/learn_auto.cpp)
add_executable(learn_shared_ptr src/learn_shared_ptr)
add_executable(learn_lambda src/learn_lambda)
add_executable(learn_functional src/learn_functional)

target_include_directories(cpp_node PUBLIC
    ${rclcpp_INCLUDE_DIRS}
)

ament_target_dependencies(cpp_node
    rclcpp
)
ament_target_dependencies(person_node
    rclcpp
)

# 安装和测试指令
install(TARGETS cpp_node  person_node learn_auto learn_shared_ptr learn_lambda learn_functional
    DESTINATION lib/${PROJECT_NAME}
)

ament_package()
