#include "rclcpp/qos.hpp"

auto qos = rclcpp::QoS(rclcpp::KeepLast(10))
    .reliable()
    .durability_volatile();

publisher_ = this->create_publisher<MsgType>("topic", qos);