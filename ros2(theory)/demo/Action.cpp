#include <rclcpp/rclcpp.hpp>
#include <rclcpp_action/rclcpp_action.hpp>
#include "action_tutorials_interfaces/action/fibonacci.hpp"

using Fibonacci = action_tutorials_interfaces::action::Fibonacci;
using GoalHandleFibonacci = rclcpp_action::ServerGoalHandle<Fibonacci>;

class FibonacciActionServer : public rclcpp::Node {
public:
    FibonacciActionServer() : Node("fibonacci_server") {
        // 创建动作服务器
        action_server_ = rclcpp_action::create_server<Fibonacci>(
            this, "fibonacci",
            std::bind(&FibonacciActionServer::handle_goal, this, _1, _2),
            std::bind(&FibonacciActionServer::handle_cancel, this, _1),
            std::bind(&FibonacciActionServer::handle_accepted, this, _1));
    }

private:
    rclcpp_action::Server<Fibonacci>::SharedPtr action_server_;

    // 目标接受回调：决定是否接受该目标
    rclcpp_action::GoalResponse handle_goal(
        const rclcpp_action::GoalUUID &uuid,
        std::shared_ptr<const Fibonacci::Goal> goal) {
        if (goal->order > 0) return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
        else return rclcpp_action::GoalResponse::REJECT;
    }

    // 取消回调
    rclcpp_action::CancelResponse handle_cancel(
        const std::shared_ptr<GoalHandleFibonacci> goal_handle) {
        // 可以检查任务是否允许取消
        return rclcpp_action::CancelResponse::ACCEPT;
    }

    // 目标被接受后执行（在新线程中）
    void handle_accepted(const std::shared_ptr<GoalHandleFibonacci> goal_handle) {
        std::thread{[this, goal_handle]() { execute(goal_handle); }}.detach();
    }

    void execute(const std::shared_ptr<GoalHandleFibonacci> goal_handle) {
        auto goal = goal_handle->get_goal();
        // 执行任务，周期发送反馈...
        for (int i = 0; i < goal->order; ++i) {
            if (goal_handle->is_canceling()) {
                goal_handle->canceled();
                return;
            }
            // 发布反馈
            auto feedback = std::make_shared<Fibonacci::Feedback>();
            feedback->partial_sequence = sequence;
            goal_handle->publish_feedback(feedback);
            // 模拟计算...
        }
        // 发送最终结果
        auto result = std::make_shared<Fibonacci::Result>();
        result->sequence = sequence;
        goal_handle->succeed(result);
    }
};