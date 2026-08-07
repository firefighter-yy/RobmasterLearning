# robmaster_LearningPlan

主要学习方向为雷达，希望能带来一些学习帮助。

## 目录一览

| 目录 | 说明 |
|---|---|
| `bash/` | Linux Shell 基础 — 前 40 个知识点有对应 demo |
| `Perceptron/` | 机器学习基础 — 感知机实现 |
| `ROS2(practice)/` | ROS2 实践 — 节点构造、C++ 特性、话题通信 |
| `ros2(theory)/` | ROS2 理论 — QoS、Action、参数、生命周期等 demo |
| `DaHengCamera/` | 大恒相机驱动 |
| `HaiKangCamera/` | 海康相机驱动 |
| `Radar/` | 雷达部分代码 |
| `git_learn/` | Git 学习笔记 |
| `TensorRT/`  | TensorRT基础 |
| `docs/` | 各模块配套图解 |

## 学习路线

建议按以下顺序学习，每步都以前一步为基础：

```
Shell 基础 → 感知机 → ROS2 → 相机驱动(了解即可) → 雷达(主要了解旧雷达的高耦合性，培养工程思维)
```

1. **bash/** — Linux 基本操作与脚本编写，雷达开发的基础环境能力
2. **Perceptron/** — 理解感知机算法，建立基本的 ML 概念（由于网络在识别方面越来越准确且迅速，需要重点学习，后期会更新笔记）
3. **ROS2** — 先通读 `ros2(theory)/` 理解核心概念（节点、话题、服务、Action、QoS），再到 `ROS2(practice)/` 动手写节点
4. **DaHangCamera / HaiKangCamera** — 相机驱动调用与图像采集，为雷达感知做准备
5. **Radar/** — 核心内容，综合运用前面所有知识

## 环境配置

- Ubuntu 24.04
- python >=3.9.25
- OpenCV >= 4.6.0
- DaHeng 相机 SDK
- HaiKang 相机 SDK
- ROS2 Jazzy
- TensorRT10.16.1(可选)

## 各模块说明

### 前置知识

开始雷达学习前，建议掌握以下基础：

- 多线程、互斥锁、深度队列
- 相机驱动调用
- 通信协议（主要关于数据包）
- CRC 检验(作为了解即可，在实际比赛中可直接参考事例)

### 模块详情

**bash/** — 前 40 个知识点的 Shell 脚本 demo，适合零基础入门 Linux 操作。

**Perceptron/** — 感知机的简单实现，帮助理解分类器基本原理。

**ROS2** — 分为实践与理论两部分：
- `practice/`：ROS2 功能包项目。第一层可执行文件在 src 中（基础节点构造与日志输出）；`demo_cpp/` 关于 C++ 新特性应用与简单节点构造；`pkg_demo_cpp_topic/` 关于节点定时发布信息。
- `theory/`：ROS2 新特性的简单学习 demo，包含 QoS、Action、生命周期、参数、Server/Client 等。

**DaHangCamera / HaiKangCamera** — 相机驱动示例。每个模块内均有对应的 `.md` 说明文件（`DaHeng.md` / `HaiKang.md`），运行前建议先查看。

- 大恒相机：修改 CMakeLists 后执行 `run_camera_fixed.sh`
- 海康相机：修改 CMakeLists，先执行 `build.sh` 再执行 `run.sh`；使用完可执行 `safe_clean.sh` 清理；连接相机出错时执行 `test_camera.sh`

**Radar/** — 项目的核心内容，包含 2025 TUP 战队的雷达实现代码。子目录：

| 目录 | 说明 |
|---|---|
| `Camera/` | 相机相关处理 |
| `Radar/` | 雷达核心逻辑 |
| `Detectors/` | 检测器 |
| `UART/` | 串口通信 |
| `praticeUART/` | UART 通信练习 |
| `Common/` | 公共模块 |

**git_learn/** — Git 基础操作笔记（init、add、commit、push、分支管理），学习资料为狂神说 Java 与交互式学习网站。

**TensorRT** —— 有关tensorrt的基础内容

**docs/** — 各模块的图解图片，学习对应模块时可配合查看。

> 各模块目录下大多有 `学习.md` 说明文件（相机模块为 `DaHeng.md` / `HaiKang.md`），建议进入具体模块前先阅读。
