#include "rclcpp/rclcpp.hpp"
#include "example_interfaces/srv/add_two_ints.hpp"

class AddTwoIntsClient : public rclcpp::Node
{
public:
    AddTwoIntsClient() : Node("add_two_ints_client"){}

    void call_service(int64_t a,int64_t b)
    {
        //创建客户端
        client_ = this->create_client<example_interfaces::srv::AddTwoInts>("add_two_ints");
        while (!client_->wait_for_service(std::chrono::seconds(1))){
            if(!rclcpp::ok()) {
                RCLCPP_ERROR(this->get_logger(), "Interrupted while waiting.");
                return;
            }

            auto request = std::make_shared<example_interfaces::srv::AddTwoInts::Request>();
            request->a = a;
            request->b = b;

            // 同步调用
            auto result = client_->async_send_request(request).get();   //阻塞直到响应
            RCLCPP_INFO(this->get_logger(), "Result: %ld", result->sum);
        }
    }

private:
    rclcpp::Client<example_interfaces::srv::AddTwoInts>::SharedPtr client_;
};

int main(int argc,char **argv)
{
    rclcpp::init(argc,argv);
    auto client_node = std::make_shared<AddTwoIntsClient>();
    client_node->call_service(5,3);
    rclcpp::shutdown();
    return 0;
}