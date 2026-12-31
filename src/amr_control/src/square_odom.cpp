#include <rclcpp/rclcpp.hpp>
#include <nav_msgs/msg/odometry.hpp>
#include <geometry_msgs/msg/twist_stamped.hpp>
#include <tf2/utils.hpp>
#include <tf2_geometry_msgs/tf2_geometry_msgs.hpp>
#include <chrono>
#include <cmath>
#include <algorithm>

using namespace std::chrono_literals;

class SquareOdom: public rclcpp::Node {
    public: 
        SquareOdom() : Node("square_odom") {
            subscription_ = this->create_subscription<nav_msgs::msg::Odometry>(
                "odom", 10, 
                std::bind(&SquareOdom::odom_callback, this, std::placeholders::_1)
            );

            side_length_ = this->declare_parameter("side_length", 1.0);
            speed_ = this->declare_parameter("speed", 0.2);
            turn_rate_ = this->declare_parameter("turn_rate", 0.5);

            publisher_ = this->create_publisher<geometry_msgs::msg::TwistStamped>("cmd_vel", 10);

            timer_ = this->create_timer(50ms, std::bind(&SquareOdom::timer_callback, this));
        }

    private:
        void odom_callback(const nav_msgs::msg::Odometry & msg) {
            x_ = msg.pose.pose.position.x;
            y_ = msg.pose.pose.position.y;
            yaw_ = tf2::getYaw(msg.pose.pose.orientation);

            RCLCPP_INFO_THROTTLE(this->get_logger(), *this->get_clock(), 500, "x %.2f  y %.2f  yaw %.2f", x_, y_, yaw_);

            if (!have_odom) {
                start_x_ = x_;
                start_y_ = y_;
                start_yaw_ = yaw_;
                have_odom = true;
            }
        }

        void timer_callback() {
            if (!have_odom) {
                return;
            }

            double distance = std::hypot(x_ - start_x_, y_ - start_y_);
            double distance_left = side_length_ - distance;

            double target_yaw = start_yaw_ + M_PI / 2;
            double yaw_left = target_yaw - yaw_;
            // yaw jumps from -pi to pi so we bring the yaw_left back in range instead of increasing by a full turn (when it goes negative)
            // otherwise the robot keeps spinning at a turn
            yaw_left = std::atan2(std::sin(yaw_left), std::cos(yaw_left));

            geometry_msgs::msg::TwistStamped msg;
            msg.header.stamp = this->now();

            if (sides_done < 4) {
                if (!turning_) {
                    if (distance < side_length_) {
                        msg.twist.linear.x = std::clamp(1.0 * distance_left, 0.02, speed_);
                    }

                    else {
                        turning_ = true;
                    }
                } 

                else {
                    if (yaw_left > 0) {
                        msg.twist.angular.z = std::clamp(2.0 * yaw_left, 0.05, turn_rate_);
                    }

                    else {
                        start_x_ = x_;
                        start_y_ = y_;
                        start_yaw_ += M_PI / 2;
                        turning_ = false;
                        sides_done++;
                    }
                }
            }

            publisher_->publish(msg);
        }

        double x_ = 0.0;
        double y_ = 0.0;
        double yaw_ = 0.0;

        bool have_odom = false;
        bool turning_ = false;
        int sides_done = 0;

        double start_x_ = 0.0;
        double start_y_ = 0.0;
        double start_yaw_ = 0.0;

        double side_length_;
        double speed_;
        double turn_rate_;

        rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr subscription_;
        rclcpp::Publisher<geometry_msgs::msg::TwistStamped>::SharedPtr publisher_;
        rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);      
    rclcpp::spin(std::make_shared<SquareOdom>());
    rclcpp::shutdown();
    return 0;
}