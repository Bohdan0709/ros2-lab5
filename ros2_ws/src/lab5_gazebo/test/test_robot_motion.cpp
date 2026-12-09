#include <chrono>
#include <memory>
#include <thread>

#include <gtest/gtest.h>
#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include "nav_msgs/msg/odometry.hpp"

using namespace std::chrono_literals;

TEST(GazeboMotionTest, MovesForward06MetersIn3Seconds)
{
  if (!rclcpp::ok()) {
    rclcpp::init(0, nullptr);
  }

  auto node = std::make_shared<rclcpp::Node>("robot_motion_tester");
  rclcpp::executors::SingleThreadedExecutor executor;
  executor.add_node(node);

  bool has_odom = false;
  double current_x = 0.0;
  rclcpp::Time current_stamp(0, 0, RCL_ROS_TIME);

  auto odom_sub = node->create_subscription<nav_msgs::msg::Odometry>(
    "/odom", 10,
    [&](const nav_msgs::msg::Odometry::SharedPtr msg) {
      current_x = msg->pose.pose.position.x;
      current_stamp = rclcpp::Time(msg->header.stamp);
      has_odom = true;
    });

  auto cmd_pub = node->create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);

  // 1. Чекаємо на перше повідомлення одометрії від Gazebo через міст
  auto wall_start = std::chrono::steady_clock::now();
  while (!has_odom && (std::chrono::steady_clock::now() - wall_start < 10s)) {
    executor.spin_some();
    std::this_thread::sleep_for(20ms);
  }
  ASSERT_TRUE(has_odom) << "Не вдалося отримати дані з /odom! Перевірте, чи запущена симуляція.";

  const double x_init = current_x;
  const rclcpp::Time t_start = current_stamp;
  RCLCPP_INFO(node->get_logger(), "Початкова позиція: x_init = %.4f м", x_init);

  // 2. Публікуємо v = 0.2 м/с у /cmd_vel протягом 3.0 с симуляційного часу
  geometry_msgs::msg::Twist move_cmd;
  move_cmd.linear.x = 0.2;
  move_cmd.angular.z = 0.0;

  wall_start = std::chrono::steady_clock::now();
  while ((current_stamp - t_start).seconds() < 3.0 &&
         (std::chrono::steady_clock::now() - wall_start < 20s))
  {
    cmd_pub->publish(move_cmd);
    executor.spin_some();
    std::this_thread::sleep_for(20ms);
  }

  // 3. Зупиняємо робота та даємо одометрії оновитися
  geometry_msgs::msg::Twist stop_cmd;
  stop_cmd.linear.x = 0.0;
  stop_cmd.angular.z = 0.0;

  const rclcpp::Time t_stop = current_stamp;
  wall_start = std::chrono::steady_clock::now();
  while ((current_stamp - t_stop).seconds() < 0.4 &&
         (std::chrono::steady_clock::now() - wall_start < 5s))
  {
    cmd_pub->publish(stop_cmd);
    executor.spin_some();
    std::this_thread::sleep_for(20ms);
  }

  const double x_new = current_x;
  RCLCPP_INFO(
    node->get_logger(),
    "Кінцева позиція: x_new = %.4f м (пройдено %.4f м, очікувалось 0.6000 м)",
    x_new, x_new - x_init);

  // 4. Перевіряємо переміщення на 0.6 м із допустимою похибкою 0.05 м
  EXPECT_NEAR(x_new, x_init + 0.6, 0.05);

  executor.remove_node(node);
  odom_sub.reset();
  cmd_pub.reset();
  node.reset();
  rclcpp::shutdown();
}