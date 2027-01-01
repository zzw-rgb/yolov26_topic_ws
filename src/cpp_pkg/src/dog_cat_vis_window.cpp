// ========== 头文件导入区 ==========
// 自定义窗口头文件
#include "cpp_pkg/dog_cat_vis_window.hpp"

// Qt 核心组件：用于界面布局、控件渲染、消息弹窗
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPixmap>
#include <QMessageBox>
#include <QString>

// CV-Bridge + OpenCV：用于 ROS 2 图片消息与 OpenCV 图片格式互转、图像处理
#include "cv_bridge/cv_bridge.h"
#include "sensor_msgs/msg/image.hpp"
#include "opencv2/opencv.hpp"
#include "opencv2/imgproc/imgproc.hpp"

// ========== 类构造函数实现 ==========
/**
 * @brief 猫狗识别可视化窗口构造函数
 * @param ros_node ROS 2 节点共享指针，用于创建发布者/订阅者
 * @param parent 父窗口指针，用于 Qt 窗口层级管理
 * @details 完成 Qt 界面初始化、ROS 2 通信初始化、信号槽绑定、窗口属性设置
 */
DogCatVisWindow::DogCatVisWindow(rclcpp::Node::SharedPtr ros_node, QWidget *parent)
    : QWidget(parent), ros2_node_(ros_node)
{
    initQtUI();     // 初始化 Qt 界面控件与布局
    initROS2Comm(); // 初始化 ROS 2 发布者与订阅者

    // 绑定跨线程信号槽：将 ROS 2 回调线程的数据转发到 Qt 主线程（避免界面卡死）
    connect(this, &DogCatVisWindow::sendDetectResultToQt, this, &DogCatVisWindow::onUpdateDetectResult);

    // 设置窗口基础属性
    this->setWindowTitle("YOLOv26 猫狗识别-ROS2+Qt可视化");
    this->resize(900, 700);
    this->setStyleSheet("background-color: #f8f9fa;");
}

// ========== 槽函数实现区 ==========
/**
 * @brief 更新 Qt 界面的识别结果与图片
 * @param category 识别类别（字符串，来自 ROS 2 消息）
 * @param confidence 识别置信度（浮点型，来自 ROS 2 消息）
 * @param img 转换后的 Qt 格式图片，用于界面显示
 * @details 该槽函数运行在 Qt 主线程，安全更新界面控件内容
 */
void DogCatVisWindow::onUpdateDetectResult(const QString &category, float confidence, const QImage &img)
{
    // 格式化识别信息文本
    QString info_text = QString("=== 识别结果 ===\n类别：%1\n置信度：%2")
                        .arg(category).arg(confidence, 0, 'f', 2);
    
    // 更新信息标签内容与样式
    info_label_->setText(info_text);
    info_label_->setStyleSheet("font-size: 16px; padding: 15px; background: white; border-radius: 8px;");

    // 转换 QImage 为 QPixmap，保持宽高比缩放后更新图片标签
    QPixmap pixmap = QPixmap::fromImage(img);
    img_label_->setPixmap(pixmap.scaled(img_label_->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

/**
 * @brief 「切换下一张图片」按钮点击槽函数
 * @details 构建 ROS 2 控制指令消息，发布「next_image」指令，弹出操作提示弹窗
 */
void DogCatVisWindow::onSwitchNextClicked()
{
    // 构建控制指令消息
    auto cmd_msg = status_interfaces::msg::ControlCmd();
    cmd_msg.cmd_type = "next_image";  // 指令类型：切换下一张
    cmd_msg.is_valid = true;          // 标记指令有效
    cmd_msg.stamp = ros2_node_->get_clock()->now();  // 填充当前 ROS 2 系统时间戳

    // 发布控制指令到 /control_cmd 话题
    cmd_pub_->publish(cmd_msg);
    
    // 弹出操作成功提示弹窗
    QMessageBox::information(this, "操作提示", "已发送「切换下一张图片」指令！", QMessageBox::Ok);
}

/**
 * @brief 「切换上一张图片」按钮点击槽函数
 * @details 构建 ROS 2 控制指令消息，发布「prev_image」指令，弹出操作提示弹窗
 */
void DogCatVisWindow::onSwitchPrevClicked()
{
    // 构建控制指令消息
    auto cmd_msg = status_interfaces::msg::ControlCmd();
    cmd_msg.cmd_type = "prev_image";  // 指令类型：切换上一张
    cmd_msg.is_valid = true;          // 标记指令有效
    cmd_msg.stamp = ros2_node_->get_clock()->now();  // 填充当前 ROS 2 系统时间戳

    // 发布控制指令到 /control_cmd 话题
    cmd_pub_->publish(cmd_msg);
    
    // 弹出操作成功提示弹窗
    QMessageBox::information(this, "操作提示", "已发送「切换上一张图片」指令！", QMessageBox::Ok);
}

// ========== 私有成员函数实现区 ==========
/**
 * @brief 初始化 Qt 界面控件与布局
 * @details 创建图片标签、信息标签、上下张切换按钮，构建垂直/水平布局，绑定按钮信号槽
 */
void DogCatVisWindow::initQtUI()
{
    // 1. 创建图片显示标签：用于展示识别后的图片
    img_label_ = new QLabel("等待接收识别图片...");
    img_label_->setAlignment(Qt::AlignCenter);  // 内容居中对齐
    img_label_->setStyleSheet("border: 2px solid #ced4da; background: white; border-radius: 8px;");

    // 2. 创建识别信息标签：用于展示类别与置信度
    info_label_ = new QLabel("等待接收识别结果...");
    info_label_->setAlignment(Qt::AlignCenter);  // 内容居中对齐

    // 3. 创建「切换下一张图片」按钮
    switch_next_btn_ = new QPushButton("切换下一张图片");
    switch_next_btn_->setStyleSheet(
        "QPushButton { font-size:14px; padding:12px 30px; background:#0d6efd; color:white; border:none; border-radius:8px; }"
        "QPushButton:hover { background:#0b5ed7; }"
        "QPushButton:pressed { background:#0a58ca; }"
    );
    switch_next_btn_->setMinimumWidth(200);  // 设置最小宽度，保证布局美观

    // 4. 创建「切换上一张图片」按钮
    switch_prev_btn_ = new QPushButton("切换上一张图片");
    switch_prev_btn_->setStyleSheet(
        "QPushButton { font-size:14px; padding:12px 30px; background:#6c757d; color:white; border:none; border-radius:8px; }"
        "QPushButton:hover { background:#5c636a; }"
        "QPushButton:pressed { background:#4d5154; }"
    );
    switch_prev_btn_->setMinimumWidth(200);  // 设置最小宽度，保证布局美观

    // 5. 构建界面布局
    auto main_layout = new QVBoxLayout(this);  // 窗口主布局（垂直布局）
    auto btn_layout = new QHBoxLayout();       // 按钮布局（水平布局）
    main_layout->setSpacing(20);               // 设置布局内控件间距
    main_layout->setContentsMargins(30, 30, 30, 30);  // 设置布局外边距

    // 6. 组装按钮布局（水平居中，按钮之间保留间距）
    btn_layout->addStretch();
    btn_layout->addWidget(switch_prev_btn_);
    btn_layout->addSpacing(30);  // 两个按钮之间的间距
    btn_layout->addWidget(switch_next_btn_);
    btn_layout->addStretch();

    // 7. 组装主布局（图片标签占比8，信息标签占比1，按钮布局占比1）
    main_layout->addWidget(img_label_, 8);
    main_layout->addWidget(info_label_, 1);
    main_layout->addLayout(btn_layout, 1);

    // 8. 绑定按钮点击信号与对应槽函数
    connect(switch_next_btn_, &QPushButton::clicked, this, &DogCatVisWindow::onSwitchNextClicked);
    connect(switch_prev_btn_, &QPushButton::clicked, this, &DogCatVisWindow::onSwitchPrevClicked);
}

/**
 * @brief 初始化 ROS 2 通信组件
 * @details 创建控制指令发布者、识别结果订阅者，输出初始化完成日志
 */
void DogCatVisWindow::initROS2Comm()
{
    // 1. 创建控制指令发布者（发布到 /control_cmd 话题，QoS 队列大小 10）
    cmd_pub_ = ros2_node_->create_publisher<status_interfaces::msg::ControlCmd>(
        "/control_cmd",
        10
    );

    // 2. 创建识别结果订阅者（订阅 /detect_result 话题，QoS 队列大小 10，绑定回调函数）
    detect_sub_ = ros2_node_->create_subscription<status_interfaces::msg::DetectResult>(
        "/detect_result",
        10,
        std::bind(&DogCatVisWindow::ros2DetectCallback, this, std::placeholders::_1)
    );

    // 3. 输出 ROS 2 通信初始化完成日志
    RCLCPP_INFO(ros2_node_->get_logger(), "ROS2 通信初始化完成，已订阅 /detect_result，已创建 /control_cmd 发布者");
}

/**
 * @brief ROS 2 识别结果话题回调函数
 * @param msg 识别结果消息共享指针（包含图片、类别、置信度）
 * @details 运行在 ROS 2 回调线程，完成图片格式转换，发送信号到 Qt 主线程更新界面
 */
void DogCatVisWindow::ros2DetectCallback(const status_interfaces::msg::DetectResult::SharedPtr msg)
{
    try
    {
        // 步骤 1：ROS 2 Image 消息 -> OpenCV Mat 图片（BGR8 编码）
        cv_bridge::CvImagePtr cv_ptr = cv_bridge::toCvCopy(
            msg->image,
            sensor_msgs::image_encodings::BGR8
        );
        cv::Mat cv_img = cv_ptr->image;

        // 步骤 2：OpenCV Mat -> Qt QImage（格式转换，RGB 编码适配 Qt 显示）
        QImage qt_img(
            cv_img.data,
            cv_img.cols,
            cv_img.rows,
            static_cast<int>(cv_img.step),
            QImage::Format_RGB888
        );
        qt_img = qt_img.rgbSwapped();  // BGR -> RGB 转换，保证图片颜色正确

        // 步骤 3：提取识别信息（类别、置信度）
        QString category = QString::fromStdString(msg->category);
        float confidence = msg->confidence;

        // 步骤 4：发送跨线程信号，通知 Qt 主线程更新界面
        emit sendDetectResultToQt(category, confidence, qt_img);
    }
    catch (cv_bridge::Exception &e)
    {
        // 捕获图片格式转换异常，输出错误日志
        RCLCPP_ERROR(ros2_node_->get_logger(), "CV-Bridge 图片转换失败：%s", e.what());
    }
}
