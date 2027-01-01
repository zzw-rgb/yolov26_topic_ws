#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# 声明Python解释器与文件编码格式，确保跨环境运行兼容性

# -------------------------- 模块导入区 --------------------------
# 系统内置模块：用于路径处理、文件遍历
import os

# 第三方图像处理模块：用于图片读取、绘制标注
import cv2
import numpy as np

# YOLOv26 目标检测框架：用于加载模型、执行目标推理
from ultralytics import YOLO

# ROS 2 Python 核心模块：用于节点创建、消息通信
import rclpy
from rclpy.node import Node

# ROS 2 图片格式转换工具：实现 OpenCV 图片与 ROS 2 Image 消息互转
from cv_bridge import CvBridge, CvBridgeError

# 自定义消息接口：从 status_interfaces 功能包导入识别结果与控制指令消息
from status_interfaces.msg import DetectResult, ControlCmd
from builtin_interfaces.msg import Time

# ROS 2 内置消息类型：用于封装图像数据进行发布
from sensor_msgs.msg import Image

# -------------------------- 节点类定义区 --------------------------
class DogCatDetectNode(Node):
    """
    猫狗识别核心节点（继承 ROS 2 Node 基类）
    核心功能：
    1. 加载 YOLOv26 目标检测模型，优先读取本地模型，本地无则自动下载
    2. 遍历指定目录下的图片文件，筛选有效 jpg/png 格式
    3. 定时器周期性执行图片识别，持续发布识别结果，保证订阅端实时接收
    4. 订阅控制指令话题，响应「切换下一张图片」指令
    5. 解析 YOLO 推理结果，绘制目标检测框与置信度标注，封装并发布 ROS 2 消息
    """
    def __init__(self):
        """
        节点初始化函数：
        完成工具实例化、参数配置、发布者/订阅者/定时器创建，执行首次图片识别
        """
        # 1. 初始化 ROS 2 节点，指定节点名称（唯一标识）
        super().__init__("dog_cat_detect_node")
        
        # 2. 关键工具实例化
        self.bridge = CvBridge()  # OpenCV 与 ROS 2 图片格式转换工具
        
        # 3. 路径与参数配置
        # 3.1 获取当前脚本绝对路径，避免相对路径导致的文件查找错误
        self.script_abspath = os.path.dirname(os.path.abspath(__file__))
        
        # 3.2 YOLOv26 模型路径配置与加载
        model_path = os.path.join(self.script_abspath, "models", "yolo26n.pt")
        if os.path.exists(model_path):
            self.yolov26_model = YOLO(model_path)
            self.get_logger().info(f"✅ 成功加载本地模型：{model_path}")
        else:
            self.get_logger().warn(f"⚠ 本地模型不存在，将自动下载默认 yolo26n.pt 模型")
            self.yolov26_model = YOLO("yolo26n.pt")
        
        # 3.3 测试图片目录配置
        self.image_dir = os.path.join(self.script_abspath, "data")
        
        # 3.4 筛选目录下有效图片文件（仅支持 .jpg / .png 格式）
        self.image_files = []
        if os.path.exists(self.image_dir):
            self.image_files = [
                f for f in os.listdir(self.image_dir) 
                if f.endswith((".jpg", ".png"))
            ]
        else:
            self.get_logger().error(f"❌ 图片目录不存在，路径：{self.image_dir}")
        
        # 3.5 运行参数初始化
        self.current_image_idx = 0  # 当前待识别图片索引（初始化为第 0 张）
        self.target_classes = ["cat", "dog"]  # 目标识别类别：仅关注猫和狗
        self.publish_interval = 5.0  # 定时器发布间隔（单位：秒），可按需调整
        self.best_box = None  # 存储置信度最高的目标框信息
        self.best_cls_name = None  # 存储置信度最高的目标类别
        self.best_conf = 0.0  # 存储置信度最高的目标置信度
        
        # 4. ROS 2 发布者创建：发布识别结果到 /detect_result 话题
        self.detect_result_pub = self.create_publisher(
            msg_type=DetectResult,
            topic="/detect_result",
            qos_profile=10  # 消息队列大小，防止消息堆积
        )
        
        # 5. ROS 2 订阅者创建：订阅 /control_cmd 话题的控制指令
        self.control_cmd_sub = self.create_subscription(
            msg_type=ControlCmd,
            topic="/control_cmd",
            callback=self.control_cmd_callback,
            qos_profile=10  # 消息队列大小
        )
        
        # 6. ROS 2 定时器创建：周期性触发图片识别与结果发布
        self.publish_timer = self.create_timer(
            timer_period_sec=self.publish_interval,
            callback=self.timer_callback
        )
        
        # 7. 初始化完成日志输出（用于调试与状态确认）
        self.get_logger().info(f"🚀 YOLOv26 猫狗识别节点已成功启动！")
        self.get_logger().info(f"📷 检测到 {len(self.image_files)} 张有效测试图片")
        self.get_logger().info(f"⏱  定时器已启动，每 {self.publish_interval} 秒发布一次识别结果")
        
        # 8. 执行首次图片识别（提升体验，无需等待定时器首次触发）
        self.detect_current_image()

    # -------------------------- 辅助工具函数区 --------------------------
    def get_current_ros_time(self):
        """
        辅助函数：获取当前 ROS 2 系统时间，封装为 builtin_interfaces/Time 消息格式
        返回值：ROS 2 Time 消息实例（包含秒级与纳秒级时间戳）
        """
        now = self.get_clock().now()
        ros_time = Time()
        ros_time.sec = now.seconds_nanoseconds()[0]    # 提取秒级时间戳
        ros_time.nanosec = now.seconds_nanoseconds()[1] # 提取纳秒级时间戳
        
        return ros_time

    # -------------------------- 定时器回调函数区 --------------------------
    def timer_callback(self):
        """
        定时器周期性回调函数
        功能：每隔 publish_interval 秒触发一次，调用核心识别函数，保证消息持续推送
        作用：让 CPP 订阅节点随时启动都能获取到有效识别结果，避免数据丢失
        """
        self.detect_current_image()

    # -------------------------- 核心业务函数区 --------------------------
    def detect_current_image(self):
        """
        核心业务函数：执行图片识别、结果解析、标注绘制、消息封装与发布
        执行流程：
        1. 前置校验（有效图片判断、索引越界处理）
        2. 加载当前索引对应的图片文件
        3. 调用 YOLOv26 模型执行目标推理
        4. 解析推理结果，提取猫狗类别与最高置信度
        5. 绘制目标检测框与文字标注（可视化识别结果）
        6. 封装 DetectResult 消息，转换图片格式并发布
        """
        # 步骤 1：前置校验 - 判断是否存在有效图片文件
        if not self.image_files:
            self.get_logger().error("❌ 无有效测试图片，无法执行识别任务！")
            return
        
        # 步骤 2：索引越界处理 - 超出图片数量后循环回到第 0 张
        if self.current_image_idx >= len(self.image_files):
            self.current_image_idx = 0
        # 补充：索引小于 0 时，循环回到最后一张
        if self.current_image_idx < 0:
            self.current_image_idx = len(self.image_files) - 1
        
        # 步骤 3：加载当前索引对应的图片文件
        image_filename = self.image_files[self.current_image_idx]
        image_path = os.path.join(self.image_dir, image_filename)
        cv_image = cv2.imread(image_path)
        
        # 步骤 4：图片加载校验 - 判断图片是否成功读取
        if cv_image is None:
            self.get_logger().error(f"❌ 无法加载图片文件，路径：{image_path}")
            self.current_image_idx += 1
            return
        
        # 步骤 5：调用 YOLOv26 模型执行目标推理
        results = self.yolov26_model(cv_image)
        
        # 步骤 6：初始化识别结果参数
        category = "unknown"  # 识别类别默认值：未知
        confidence = 0.0      # 置信度默认值：0.0
        self.best_box = None  # 重置最高置信度目标框
        self.best_cls_name = None  # 重置最高置信度目标类别
        self.best_conf = 0.0  # 重置最高置信度
        
        # 步骤 7：解析推理结果，提取目标信息
        for result in results:
            boxes = result.boxes
            if boxes is not None:
                for box in boxes:
                    # 7.1 提取当前检测框的类别名称与置信度
                    cls_name = self.yolov26_model.names[int(box.cls)]
                    conf = float(box.conf)
                    
                    # 7.2 仅筛选目标类别（猫/狗），并更新最高置信度结果
                    if cls_name in self.target_classes:
                        if conf > self.best_conf:
                            self.best_conf = conf
                            self.best_cls_name = cls_name
                            self.best_box = box.xyxy[0]  # 存储最高置信度目标框坐标
        
        # 步骤 8：更新全局识别结果
        if self.best_cls_name is not None and self.best_conf > 0.0:
            category = self.best_cls_name
            confidence = self.best_conf
        
        # 步骤 9：绘制最高置信度目标的检测框与文字标注
        if self.best_box is not None:
            # 9.1 提取检测框坐标（xyxy 格式：左上x、左上y、右下x、右下y）
            x1, y1, x2, y2 = map(int, self.best_box)  # 转换为整数像素坐标
            
            # 9.2 绘制目标检测矩形框（红色，线条粗细 2）
            cv2.rectangle(
                img=cv_image,
                pt1=(x1, y1),
                pt2=(x2, y2),
                color=(0, 0, 255),  # BGR 颜色格式：红色
                thickness=2
            )
            
            # 9.3 绘制检测框文字标注（类别+置信度，红色，字体缩放 0.6）
            box_label = f"{self.best_cls_name}: {self.best_conf:.2f}"
            cv2.putText(
                img=cv_image,
                text=box_label,
                org=(x1, y1 - 10),  # 文字位置：检测框左上上方 10 像素
                fontFace=cv2.FONT_HERSHEY_SIMPLEX,
                fontScale=0.6,
                color=(0, 0, 255),  # 文字颜色：与检测框一致（红色）
                thickness=2
            )
        
        # 步骤 10：绘制全局识别结果标注（图片顶部，绿色，方便整体查看）
        cv2.putText(
            img=cv_image,
            text=f"Class: {category}, Conf: {confidence:.2f}",
            org=(10, 30),
            fontFace=cv2.FONT_HERSHEY_SIMPLEX,
            fontScale=1,
            color=(0, 255, 0),  # BGR 颜色格式：绿色
            thickness=2
        )
        
        # 步骤 11：封装 DetectResult 消息并发布
        detect_msg = DetectResult()
        
        # 11.1 转换 OpenCV 图片为 ROS 2 Image 消息格式
        try:
            detect_msg.image = self.bridge.cv2_to_imgmsg(cv_image, encoding="bgr8")
        except CvBridgeError as e:
            self.get_logger().error(f"❌ 图片格式转换失败，错误信息：{str(e)}")
            return
        
        # 11.2 填充消息其他字段
        detect_msg.category = category
        detect_msg.confidence = confidence
        detect_msg.stamp = self.get_current_ros_time()
        
        # 11.3 发布识别结果消息
        self.detect_result_pub.publish(detect_msg)
        self.get_logger().info(f"📤 已发布识别结果：{image_filename} -> {category} ({confidence:.2f})")

    # -------------------------- 订阅回调函数区 --------------------------
    def control_cmd_callback(self, msg):
        """
        控制指令订阅回调函数
        功能：接收 /control_cmd 话题的消息，响应「切换下一张图片」指令
        参数 msg：订阅到的 ControlCmd 消息实例
        逻辑：仅处理有效指令（is_valid=True 且 cmd_type="next_image"）
        """
        # 校验指令有效性
        if msg.is_valid:
            if msg.cmd_type == "next_image":
                self.get_logger().info(f"✅ 收到有效指令：{msg.cmd_type}，切换至下一张图片")
                self.current_image_idx += 1  # 图片索引自增，切换下一张
                self.detect_current_image()  # 立即执行新图片识别（优先级高于定时器）
            elif msg.cmd_type == "prev_image":
                self.get_logger().info(f"✅ 收到有效指令：{msg.cmd_type}，切换至上一张图片")
                self.current_image_idx -= 1  # 图片索引自减，切换上一张
                self.detect_current_image()  # 立即执行新图片识别（优先级高于定时器）
            else:
                self.get_logger().warn(f"⚠ 收到无效指令：{msg.cmd_type}")
        else:
            self.get_logger().warn(f"⚠ 收到无效指令：{msg.cmd_type}（有效状态：{msg.is_valid}）")

# -------------------------- 程序入口区 --------------------------
def main(args=None):
    """
    程序主函数：ROS 2 节点启动入口
    执行流程：初始化 ROS 2 上下文 -> 创建节点实例 -> 自旋节点 -> 销毁节点
    """
    # 1. 初始化 ROS 2 Python 上下文
    rclpy.init(args=args)
    
    # 2. 创建猫狗识别节点实例
    node = DogCatDetectNode()
    
    # 3. 自旋节点，保持运行并等待回调触发（定时器/订阅消息）
    rclpy.spin(node)
    
    # 4. 程序退出时，销毁节点并关闭 ROS 2 上下文
    node.destroy_node()
    rclpy.shutdown()

# -------------------------- 脚本执行入口 --------------------------
if __name__ == "__main__":
    main()
