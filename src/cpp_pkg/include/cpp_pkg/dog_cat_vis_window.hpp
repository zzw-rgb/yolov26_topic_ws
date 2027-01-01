#ifndef DOG_CAT_VIS_WINDOW_HPP
#define DOG_CAT_VIS_WINDOW_HPP

// ========== 头文件导入区 ==========
// Qt 核心组件：用于构建可视化窗口与控件
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QImage>

// ROS 2 核心组件：用于节点通信与自定义消息处理
#include "rclcpp/rclcpp.hpp"
#include "status_interfaces/msg/detect_result.hpp"
#include "status_interfaces/msg/control_cmd.hpp"

// ========== 类声明区 ==========
/**
 * @brief 猫狗识别结果可视化窗口类
 * @details 继承 QWidget 构建 Qt 可视化窗口，实现 ROS 2 消息订阅与发布，
 *          完成识别结果、图片的实时显示，以及图片切换指令的发送
 */
class DogCatVisWindow : public QWidget
{
    Q_OBJECT  // Qt 信号槽机制必需宏，支持 AUTOMOC 自动生成信号槽相关代码（拆分文件无需手动执行 moc）

public:
    /**
     * @brief 类构造函数
     * @param ros_node ROS 2 节点共享指针，用于创建发布者/订阅者
     * @param parent 父窗口指针，用于 Qt 窗口层级管理，默认值为 nullptr
     */
    explicit DogCatVisWindow(rclcpp::Node::SharedPtr ros_node, QWidget *parent = nullptr);
    
    /**
     * @brief 类析构函数
     * @details 采用默认实现，无需手动释放资源（智能指针自动管理）
     */
    ~DogCatVisWindow() override = default;

// Qt 槽函数声明区（用于响应信号，更新界面或处理业务逻辑）
public slots:
    /**
     * @brief 更新界面识别结果与图片的槽函数
     * @param category 识别类别（Qt 字符串格式）
     * @param confidence 识别置信度（浮点型）
     * @param img 待显示的 Qt 格式图片
     * @details 运行在 Qt 主线程，安全更新界面控件内容
     */
    void onUpdateDetectResult(const QString &category, float confidence, const QImage &img);

private slots:
    /**
     * @brief 「切换下一张图片」按钮点击响应槽函数
     * @details 构建并发布「next_image」控制指令
     */
    void onSwitchNextClicked();
    
    /**
     * @brief 「切换上一张图片」按钮点击响应槽函数
     * @details 构建并发布「prev_image」控制指令
     */
    void onSwitchPrevClicked();

// 私有成员函数声明区（仅类内部调用，完成初始化与回调处理）
private:
    /**
     * @brief 初始化 Qt 界面控件与布局
     * @details 创建所有界面控件，设置样式与布局，绑定按钮信号槽
     */
    void initQtUI();
    
    /**
     * @brief 初始化 ROS 2 通信组件
     * @details 创建控制指令发布者与识别结果订阅者，绑定订阅回调函数
     */
    void initROS2Comm();
    
    /**
     * @brief ROS 2 识别结果话题回调函数
     * @param msg 识别结果消息共享指针，包含图片、类别、置信度等信息
     * @details 运行在 ROS 2 回调线程，完成图片格式转换与跨线程信号发送
     */
    void ros2DetectCallback(const status_interfaces::msg::DetectResult::SharedPtr msg);

// Qt 信号声明区（用于跨线程通信，向槽函数传递数据）
signals:
    /**
     * @brief 跨线程信号：将 ROS 2 回调线程的数据传递到 Qt 主线程
     * @param category 识别类别（Qt 字符串格式）
     * @param confidence 识别置信度（浮点型）
     * @param img 转换后的 Qt 格式图片
     * @details 解决 ROS 2 回调线程无法直接更新 Qt 界面的问题
     */
    void sendDetectResultToQt(const QString &category, float confidence, const QImage &img);

// 私有成员变量声明区（仅类内部访问，存储组件实例与状态）
private:
    // ROS 2 相关成员变量
    rclcpp::Node::SharedPtr ros2_node_;  ///< ROS 2 节点共享指针，用于通信组件创建
    rclcpp::Publisher<status_interfaces::msg::ControlCmd>::SharedPtr cmd_pub_;  ///< 控制指令发布者，发布到 /control_cmd 话题
    rclcpp::Subscription<status_interfaces::msg::DetectResult>::SharedPtr detect_sub_;  ///< 识别结果订阅者，订阅 /detect_result 话题

    // Qt 界面相关成员变量
    QLabel *img_label_ = nullptr;  ///< 图片显示标签，用于展示识别后的带标注图片
    QLabel *info_label_ = nullptr;  ///< 信息显示标签，用于展示识别类别与置信度
    QPushButton *switch_next_btn_ = nullptr;  ///< 下一张图片切换按钮，触发 next_image 指令
    QPushButton *switch_prev_btn_ = nullptr;  ///< 上一张图片切换按钮，触发 prev_image 指令
};

#endif // DOG_CAT_VIS_WINDOW_HPP
