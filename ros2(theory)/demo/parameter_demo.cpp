#include <rclcpp/rclcpp.hpp>
#include <rcl_interfaces/msg/parameter_descriptor.hpp>

class MyNode : public rclcpp::Node {
public:
    MyNode() : Node("my_node") {
        // 声明参数
        auto desc = rcl_interfaces::msg::ParameterDescriptor();
        desc.description = "The rate in Hz";
        this->declare_parameter("rate", 10.0, desc);

        // 添加回调
        callback_handle_ = this->add_on_set_parameters_callback(
            [this](const std::vector<rclcpp::Parameter> &params) {
                auto result = rcl_interfaces::msg::SetParametersResult();
                for (const auto &p : params) {
                    if (p.get_name() == "rate" && p.as_double() <= 0) {
                        result.successful = false;
                        result.reason = "Rate must be positive";
                        return result;
                    }
                }
                result.successful = true;
                return result;
            });

        // 定时器使用参数
        timer_ = this->create_wall_timer(
            std::chrono::milliseconds(static_cast<int>(1000.0 / this->get_parameter("rate").as_double())),
            [this]() { RCLCPP_INFO(this->get_logger(), "Timer triggered"); });
    }

private:
    rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::node_interfaces::OnSetParametersCallbackHandle::SharedPtr callback_handle_;
};

int main(int argc, char **argv) {
    rclcpp::init(argc, argv);
    auto node = std::make_shared<MyNode>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}