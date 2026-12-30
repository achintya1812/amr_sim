#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/twist_stamped.hpp>
#include <chrono>
#include <cmath>

using namespace std::chrono_literals;

class SquareDriver : public rclcpp::Node {
    public:
        SquareDriver() : Node("square_driver") {
            side_length_ = this->declare_parameter("side_length", 1.0);
            speed_ = this->declare_parameter("speed", 0.2);
            turn_rate_ = this->declare_parameter("turn_rate", 0.5);
            pause_time_ = this->declare_parameter("pause_time", 0.5);

            publisher_ = this->create_publisher<geometry_msgs::msg::TwistStamped>("cmd_vel", 10);

            timer_ = this->create_timer(50ms, std::bind(&SquareDriver::timer_callback, this));
        }

    private: 
        void timer_callback() {
            if (start_time_.nanoseconds() == 0) {
                start_time_ = this->now();
                return;
            }

            double elapsed = (this->now() - start_time_).seconds();
            double drive_time = side_length_ / speed_;
            double turn_time = (M_PI / 2) / turn_rate_;

            double drive_end = drive_time; 
            double pause_end = drive_end + pause_time_;
            double turn_end = pause_end + turn_time;
            double side_end = turn_end + pause_time_;

            geometry_msgs::msg::TwistStamped msg;
            msg.header.stamp = this->now();

            if (sides_done < 4) {
                if (elapsed < drive_end) {
                msg.twist.linear.x = speed_;
                }
                else if (elapsed < pause_end) { 
                    msg.twist.linear.x = 0.0;
                }
                else if (elapsed < turn_end) {
                    msg.twist.angular.z = turn_rate_;
                }
                else if (elapsed < side_end) {
                    msg.twist.angular.z = 0.0;
                }
                else {
                    sides_done++;
                    start_time_ = this->now();
                    elapsed = 0.0;
                }
            }
            publisher_->publish(msg); 
        }

        double side_length_;
        double speed_;
        double turn_rate_;
        double pause_time_;
        rclcpp::Time start_time_;
        int sides_done = 0;

        rclcpp::Publisher<geometry_msgs::msg::TwistStamped>::SharedPtr publisher_;
        rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);      
    rclcpp::spin(std::make_shared<SquareDriver>());
    rclcpp::shutdown();
    return 0;
}