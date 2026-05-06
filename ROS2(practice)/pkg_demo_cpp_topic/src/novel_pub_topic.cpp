#include <iostream>
#include <queue>
#include <string>
#include <fstream>
#include <chrono>
#include "example_interfaces/msg/string.hpp"
#include "rclcpp/rclcpp.hpp"
#include "ament_index_cpp/get_package_share_directory.hpp"  // 用于获取包路径

using namespace std::chrono_literals;

class NovelPubNode : public rclcpp::Node
{
private:
    std::queue<std::string> info_queue;
    rclcpp::Publisher<example_interfaces::msg::String>::SharedPtr novel_puber;
    rclcpp::TimerBase::SharedPtr timer;

    void callback()
    {
        if (!info_queue.empty())
        {
            auto msg = example_interfaces::msg::String();       //创建并填充数据
            msg.data = info_queue.front();                      //取出一行
            info_queue.pop();         //移除已发布的消息

            novel_puber->publish(msg);       //发布到ROS网络
            RCLCPP_INFO(get_logger(), "发布了: %s", msg.data.c_str());
        }
        else
        {
            RCLCPP_WARN(get_logger(), "队列已空，停止发布");
            timer->cancel();  // 队列为空时停止定时器
        }
    }

    //从文件读取内容到队列
    void loadNovelFromFile(const std::string& file_path)
    {
        std::ifstream file(file_path);
        if (!file.is_open())
        {
            RCLCPP_ERROR(get_logger(), "无法打开文件: %s", file_path.c_str());
            return;
        }

        std::string line;
        while (std::getline(file, line))
        {
            if (!line.empty()) 
            {
                info_queue.push(line);
                RCLCPP_DEBUG(get_logger(), "加载行: %s", line.c_str());
            }
        }
        
        file.close();
        RCLCPP_INFO(get_logger(), "共加载 %zu 行文本", info_queue.size());
    }

public:
    // 构造函数 - 初始化节点，发布者，定时器，并加载文件
    NovelPubNode(const std::string& node_name) : Node(node_name)
    {
        // 创建发布者
        novel_puber = create_publisher<example_interfaces::msg::String>("novel_line", 10);
    
        //使用ROS 2包路径
        std::string package_share_dir = ament_index_cpp::get_package_share_directory("pkg_demo_cpp_topic");
        std::string file_path = package_share_dir + "/data/novel.txt"; 
        loadNovelFromFile(file_path);
    
        // 检查是否有内容可发布
        if (info_queue.empty())
        {
            RCLCPP_ERROR(get_logger(), "队列为空，无内容可发布");
            return;
        }

        // 创建定时器，每5秒发布一行
        timer = create_wall_timer(5s, std::bind(&NovelPubNode::callback, this));
        
        RCLCPP_INFO(get_logger(), "小说发布节点已启动,将每5秒发布一行");
    }
};

int main(int argc, char** argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<NovelPubNode>("novelPub");
    
    rclcpp::spin(node);
    rclcpp::shutdown();

    return 0;
}