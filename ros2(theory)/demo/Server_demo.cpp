#include "rclcpp/rclcpp.hpp"
#include "example_interfaces/srv/add_two_ints.hpp"

using std::placeholders::_1;
using std::placeholders::_2;

class AddTwoIntsServer : public rclcpp::Node
{
public:
   AddTwoIntsServer() : Node("add_two_ints_server")
    {
      // 创建服务，绑定回调函数
      service_ = this->create_service<example_interfaces::srv::AddTwoInts>(
        "add_two_ints",
        std::bind(&AddTwoIntsServer::handle_request, this, _1, _2));
      RCLCPP_INFO(this->get_logger(), "Service ready.");
    }

private:
    void handle_request(
        const std::shared_ptr<example_interfaces::srv::AddTwoInts::Request> request,
        std::shared_ptr<example_interfaces::srv::AddTwoInts::Response> response)
        {
            reponse->sum=request->a + request->b;
            RCLCPP_INFO(this->get_logger(), "Request: %ld + %ld = %ld",
                        request->a,request->b, response->sum);
        }

        rclcpp::Service<example_interfaces::srv::AddTwoInts>::SharedPtr service_;
};

int main(int argc,char **argv)
{
    rclcpp::init(argc,argv);
    rclcpp::spin(std::make_shared<AddTwoIntsServer>());
    rclcpp::shutdown();
    return 0;
}