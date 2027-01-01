# yolov26_topic_ws

一个 ROS 2 工作空间示例：Python 端用 **YOLOv26** 对本地图片做猫/狗检测并发布结果；C++/Qt 端订阅结果进行可视化，同时通过按钮发布控制指令切换上一张/下一张图片。

> **使用前请先准备：** 仓库不含测试图片和模型权重。编译前，请把自己的猫狗图片（`.jpg` / `.png`）放进 `src/python_pkg/python_pkg/data/`。权重可以不放，首次运行时 `ultralytics` 会自动下载 `yolo26n.pt`。

## 包说明

- **`status_interfaces`**：自定义接口包
  - `status_interfaces/msg/DetectResult.msg`：检测结果（时间戳 + 图片 + 类别 + 置信度）
  - `status_interfaces/msg/ControlCmd.msg`：控制指令（时间戳 + 指令类型 + 是否有效）
- **`python_pkg`**：检测节点（Python）
  - 节点名：`dog_cat_detect_node`
  - 可执行：`ros2 run python_pkg dog_cat_detect`
  - 功能：加载 `python_pkg/models/yolo26n.pt`（若不存在会尝试自动下载），遍历 `python_pkg/data/` 下图片，周期性发布检测结果，并响应控制指令切换图片
- **`cpp_pkg`**：Qt 可视化（C++）
  - 节点名：`dog_cat_ros_qt_node`
  - 可执行：`ros2 run cpp_pkg dog_cat_qt_node`
  - 功能：订阅检测结果并显示图片/类别/置信度；按钮发布 `next_image` / `prev_image` 控制指令
  - 附带：`ros2 run cpp_pkg hello_qt`（用于验证 Qt 环境）

## 话题与消息

- **`/detect_result`**（发布者：`python_pkg`）
  - 类型：`status_interfaces/msg/DetectResult`
  - 字段：
    - `builtin_interfaces/Time stamp`
    - `sensor_msgs/Image image`
    - `string category`（`cat` / `dog` / `unknown`）
    - `float32 confidence`（0~1）
- **`/control_cmd`**（发布者：`cpp_pkg`，订阅者：`python_pkg`）
  - 类型：`status_interfaces/msg/ControlCmd`
  - 字段：
    - `builtin_interfaces/Time stamp`
    - `string cmd_type`（`next_image` / `prev_image`）
    - `bool is_valid`

## 依赖环境

- **ROS 2**（任意发行版均可，本文用 `$ROS_DISTRO` 表示）
- **OpenCV / cv_bridge**
- **Qt5（Widgets）**
- **Python 依赖**：`ultralytics`（首次运行可能触发模型下载）、`numpy`、`opencv-python`（若系统 OpenCV 已满足可不装）

Ubuntu 上常用安装方式（按需取用）：

```bash
sudo apt update
sudo apt install -y \
  ros-$ROS_DISTRO-cv-bridge \
  ros-$ROS_DISTRO-vision-opencv \
  qtbase5-dev \
  libopencv-dev

python3 -m pip install -U pip
python3 -m pip install -U ultralytics
```

## 编译

在工作空间根目录执行：

```bash
source /opt/ros/$ROS_DISTRO/setup.bash

# 可选：自动安装依赖（需要 rosdep 已初始化）
rosdep install --from-paths src -i -y

colcon build --symlink-install
source install/setup.bash
```

## 运行

建议开两个终端（每个终端都先 `source install/setup.bash`）。

终端 A：启动检测节点（发布 `/detect_result`，订阅 `/control_cmd`）

```bash
source /opt/ros/$ROS_DISTRO/setup.bash
source install/setup.bash
ros2 run python_pkg dog_cat_detect
```

终端 B：启动 Qt 可视化窗口（订阅 `/detect_result`，发布 `/control_cmd`）

```bash
source /opt/ros/$ROS_DISTRO/setup.bash
source install/setup.bash
ros2 run cpp_pkg dog_cat_qt_node
```

可选：仅验证 Qt 环境

```bash
source /opt/ros/$ROS_DISTRO/setup.bash
source install/setup.bash
ros2 run cpp_pkg hello_qt
```

## 数据与模型

- **模型**（仓库不附带）：`src/python_pkg/python_pkg/models/yolo26n.pt`
  - 节点会优先加载本地模型；若本地模型不存在，会尝试 `YOLO("yolo26n.pt")` 自动下载（需要网络）。
- **测试图片**（自备）：`src/python_pkg/python_pkg/data/`
  - 支持 `.jpg/.png`；节点会从该目录按文件名顺序读取，并可通过控制指令切换上一张/下一张。
  - 若你修改了 `data/` 内容，推荐使用 `colcon build --symlink-install`（通常无需反复安装复制文件，开发体验更好）。

## 常用排查

- **Qt 窗口起不来/找不到 Qt5**：先跑 `ros2 run cpp_pkg hello_qt`；若失败，检查是否安装 `qtbase5-dev`，以及 CMake 是否能找到 Qt5。
- **`ultralytics`/模型下载失败**：确认已 `pip install ultralytics`；无网络环境下请把 `yolo26n.pt` 放到 `src/python_pkg/python_pkg/models/`。
- **图像转换报错（cv_bridge）**：确认已安装 `ros-$ROS_DISTRO-cv-bridge` 与 `ros-$ROS_DISTRO-vision-opencv`，并且 Python/ROS 环境一致（同一终端里 source 过 ROS 2 与本工作空间）。

## 许可证

本仓库的代码使用 [Apache-2.0 许可证](LICENSE)。

运行时依赖的 [Ultralytics](https://github.com/ultralytics/ultralytics) 及其 YOLO 权重使用 AGPL-3.0 许可证，不包含在本仓库中。再发布或商用前，请先确认是否满足它的要求。
