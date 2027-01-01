cmake_minimum_required(VERSION 3.10)
project(cpp_pkg)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# 查找依赖包
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(status_interfaces REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(OpenCV REQUIRED)
find_package(Qt5 REQUIRED COMPONENTS Core Widgets Gui)

# Qt 必需配置
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON) 
set(CMAKE_AUTORCC ON) 

# 指定头文件目录
include_directories(
  include
)

# ========== 编译 hello_qt ==========
add_executable(hello_qt
  src/hello_qt.cpp
)
target_link_libraries(hello_qt
  Qt5::Core
  Qt5::Widgets
  Qt5::Gui
)

# ========== 编译 dog_cat_qt_node（添加头文件到 SOURCE，强制 moc 处理） ==========
add_executable(dog_cat_qt_node
  src/dog_cat_qt_node.cpp
  src/dog_cat_vis_window.cpp
  # 新增：将头文件加入编译列表，让 CMake 识别 Q_OBJECT 宏并生成 moc 代码
  include/cpp_pkg/dog_cat_vis_window.hpp
)

# 链接依赖
ament_target_dependencies(dog_cat_qt_node
  rclcpp
  status_interfaces
  sensor_msgs
  cv_bridge
  OpenCV
)
target_link_libraries(dog_cat_qt_node
  Qt5::Core
  Qt5::Widgets
  Qt5::Gui
)

# 安装可执行文件
install(TARGETS
  hello_qt          
  dog_cat_qt_node
  DESTINATION lib/${PROJECT_NAME}
)

# 安装头文件
install(DIRECTORY include/
  DESTINATION include/
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  set(ament_cmake_copyright_FOUND TRUE)
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
