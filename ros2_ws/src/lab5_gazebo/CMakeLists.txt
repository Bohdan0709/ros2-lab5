cmake_minimum_required(VERSION 3.20)
project(lab5_gazebo)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(nav_msgs REQUIRED)

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)

  ament_add_gtest(test_robot_motion test/test_robot_motion.cpp)
  ament_target_dependencies(test_robot_motion
    rclcpp
    geometry_msgs
    nav_msgs
  )
endif()

install(DIRECTORY worlds launch
  DESTINATION share/${PROJECT_NAME}
)

ament_package()