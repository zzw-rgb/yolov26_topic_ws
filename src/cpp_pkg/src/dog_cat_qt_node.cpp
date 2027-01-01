// ========== 头文件导入 ==========
#include <QApplication>
#include <thread>
#include "rclcpp/rclcpp.hpp"
#include "cpp_pkg/dog_cat_vis_window.hpp"

// ========== 主函数 ==========
int main(int argc, char *argv[])
{
    // 1. 初始化 Qt 应用
    QApplication app(argc, argv);

    // 2. 初始化 ROS 2 上下文
    rclcpp::init(argc, argv);

    // 3. 创建 ROS 2 节点
    auto ros2_node = std::make_shared<rclcpp::Node>("dog_cat_ros_qt_node");

    // 4. 创建 Qt 窗口并显示
    DogCatVisWindow vis_window(ros2_node);
    vis_window.show();

    // 5. 启动 ROS 2 自旋线程
    std::thread ros2_spin_thread([&]() {
        rclcpp::spin(ros2_node);
    });
    ros2_spin_thread.detach();

    // 6. 运行 Qt 应用主循环
    int app_exit_code = app.exec();

    // 7. 关闭 ROS 2 上下文
    rclcpp::shutdown();

    return app_exit_code;
}
