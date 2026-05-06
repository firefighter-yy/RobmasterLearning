cmake_minimum_required(VERSION 3.8)
project(pkg_demo_cpp_topic)

# 查找依赖
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(example_interfaces REQUIRED)
find_package(ament_index_cpp REQUIRED)

# 添加可执行文件
add_executable(novel_pub_topic src/novel_pub_topic.cpp)

# 添加目标依赖
ament_target_dependencies(novel_pub_topic
  rclcpp
  example_interfaces
  ament_index_cpp
)

# 安装可执行文件
install(TARGETS novel_pub_topic
  DESTINATION lib/${PROJECT_NAME}
)

# 安装数据文件
install(DIRECTORY data
  DESTINATION share/${PROJECT_NAME}/
)

ament_package()