#include <rclcpp/rclcpp.hpp>
int main(int argc, char **argv) {
    rclcpp::init(argc, argv);
    auto node = std::make_shared<rclcpp::Node>("simple_node");
    RCLCPP_INFO(node->get_logger(), "Running!");
    rclcpp::spin(node);
    return 0;
}
