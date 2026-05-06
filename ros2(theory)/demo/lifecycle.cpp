#include "rclcpp/rclcpp.hpp"
#include "rclcpp_lifecycle/lifecycle_node.hpp"
#include "rclcpp_lifecycle/lifecycle_publisher.hpp"
#include "std_msgs/msg/string.hpp"

class LifecycleTalker : public rclcpp_lifecycle::LifecycleNode
{
public:
    explicit LifecycleTalker(const std::string & node_name)
        : LifecycleNode(node_name)
    {
    }

    // 发布函数（在 timer 中周期性调用）
    void publish()
    {
        static size_t count = 0;
        auto msg = std::make_unique<std_msgs::msg::String>();
        msg->data = "Lifecycle HelloWorld #" + std::to_string(++count);

        // 检查 publisher 是否已激活，仅当激活时才实际发布
        if (!pub_->is_activated()) {
            RCLCPP_INFO(get_logger(), "Lifecycle publisher is inactive. Messages are not published.");
        } else {
            RCLCPP_INFO(get_logger(), "Publishing: [%s]", msg->data.c_str());
            pub_->publish(std::move(msg));
        }
    }

protected:
    // 配置阶段：创建 publisher 和 timer
    rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn
    on_configure(const rclcpp_lifecycle::State & state)
    {
        (void)state;
        pub_ = this->create_publisher<std_msgs::msg::String>("lifecycle_chatter", 10);
        timer_ = this->create_wall_timer(std::chrono::seconds(1),
                                         std::bind(&LifecycleTalker::publish, this));
        RCLCPP_INFO(get_logger(), "on_configure() called.");
        return rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn::SUCCESS;
    }

    // 激活阶段：激活 publisher（此时通信才真正启用）
    rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn
    on_activate(const rclcpp_lifecycle::State & state)
    {
        (void)state;
        pub_->on_activate();  // 关键：显式激活 publisher
        timer_->reset();
        RCLCPP_INFO(get_logger(), "on_activate() called.");
        return rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn::SUCCESS;
    }

    // 停用阶段：停用 publisher，停止通信
    rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn
    on_deactivate(const rclcpp_lifecycle::State & state)
    {
        (void)state;
        pub_->on_deactivate();
        timer_->cancel();
        RCLCPP_INFO(get_logger(), "on_deactivate() called.");
        return rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn::SUCCESS;
    }

    // 清理阶段：销毁资源
    rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn
    on_cleanup(const rclcpp_lifecycle::State & state)
    {
        (void)state;
        pub_.reset();
        timer_.reset();
        RCLCPP_INFO(get_logger(), "on_cleanup() called.");
        return rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn::SUCCESS;
    }

    // 关闭阶段：清理所有资源，准备销毁节点
    rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn
    on_shutdown(const rclcpp_lifecycle::State & state)
    {
        (void)state;
        pub_.reset();
        timer_.reset();
        RCLCPP_INFO(get_logger(), "on_shutdown() called.");
        return rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn::SUCCESS;
    }

private:
    std::shared_ptr<rclcpp_lifecycle::LifecyclePublisher<std_msgs::msg::String>> pub_;
    std::shared_ptr<rclcpp::TimerBase> timer_;
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<LifecycleTalker>("lc_talker");
    rclcpp::spin(node->get_node_base_interface());  // 进入事件循环
    rclcpp::shutdown();
    return 0;
}