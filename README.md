# SpatialVisionLab · 三维视觉实验室

SpatialVisionLab 是一个面向 **Windows x64** 的 C++17 桌面实验项目，使用 Qt Widgets、PCL、Open3D 和 OpenCV。你可以用内置数据练习点云滤波、分割、配准和网格重建，也可以把配准的 RGB-D 图像转换为点云，在三维工作区处理后投影回深度图。

![SpatialVisionLab 的 PCL 点云工作区，左侧显示原始点云，右侧显示处理结果](docs/images/SpatialVisionLab-preview.png)

## 工作区

| 页签 | 能做什么 |
| --- | --- |
| PCL 点云工作区 | 15 个示例，涵盖滤波、分割与聚类、特征、空间搜索、曲面与配准。支持 PCD / PLY、连续处理、撤销和导出。 |
| OpenCV + PCL 联动 | 10 个示例，涵盖 RGB-D 反投影、深度滤波、颜色分割、轮廓、ORB 特征和点云回投影。 |
| Open3D 工作区 | 6 个示例，涵盖体素降采样、统计去噪、法线估计、RANSAC 平面分割、DBSCAN 聚类和点到点 ICP。原始点云、处理结果、ICP 目标与撤销历史独立保存。 |
| OpenCV + Open3D 联动 | 使用本页的 RGB-D 输入生成点云，发送至 Open3D 处理，再读取 Open3D 的当前结果生成深度图。 |
| YOLO 工作区 | ONNX 图片检测与分类、6 个示例，以及 OpenCV 检测框后处理。 |

## YOLO 工作区

顶部的「YOLO 工作区」使用项目内的 OpenCV DNN 在 CPU 上运行 ONNX 图片推理。可打开图片、对照检测框、查看置信度并保存标注 PNG。

| 输出格式 | 适用模型与张量 |
| --- | --- |
| 端到端检测 | YOLO26、YOLOv10，`[1,N,6]`，每行是 `x1,y1,x2,y2,score,class` |
| 类别分数检测 | YOLOv8、YOLO11 或传统检测头的 YOLO26，`[1,4+C,N]` |
| 目标分数检测 | YOLOv5，`[1,N,5+C]`，置信度为目标分数乘类别分数 |
| 分类 | YOLO 分类模型，`[1,C]` 概率输出，展示分数最高的 5 类 |

选择与模型一致的输出格式和输入边长。支持单图、单输出、FP32、方形 NCHW 输入。类别文本每行一个名称，留空时显示类别编号。传统检测按类别执行 NMS。

在「示例」下拉框选择一项，点击「加载示例」和「开始推理」。加载时会填写模型、类别表、输出格式和输入尺寸。

| 示例 | `models/yolo/` 下的模型和图片 |
| --- | --- |
| YOLO26n 街景检测 | `yolo26n.onnx`、`bus.jpg` |
| YOLO26n 球员检测 | `yolo26n.onnx`、`zidane.jpg` |
| YOLO26n 端到端检测 | `yolo26n-e2e.onnx`、`bus.jpg` |
| YOLO11n 街景检测 | `yolo11n.onnx`、`bus.jpg` |
| YOLOv5nu 街景检测 | `yolov5nu.onnx`、`bus.jpg` |
| YOLO26n-cls 图像分类 | `yolo26n-cls.onnx`、`bus.jpg` |

检测示例使用 640×640，分类示例使用 224×224。YOLOv5nu 示例采用类别分数格式。权重、ONNX 和示例图片由 Git 忽略，迁移时可复制 `models/yolo/`，也可手动打开兼容模型和图片。[Ultralytics YOLO26 文档](https://docs.ultralytics.com/models/yolo26/)

### OpenCV 目标区域处理

检测模式下，在「检测后处理」中选择一种操作，再点击「开始推理」。YOLO 给出目标框，OpenCV 只处理框内区域。

| 操作 | 结果 |
| --- | --- |
| Canny 边缘提取 | 在框内显示灰度边缘图 |
| Otsu 自动二值化 | 将框内图像转为黑白图，并标注自动选出的阈值 |
| HSV 主色分析 | 在检测标签中显示主色相范围和该范围占彩色像素的比例 |
| 高斯模糊 | 根据目标框尺寸模糊框内图像 |

选择「仅绘制检测框」可查看标准检测结果。图像分类输出整张图的类别，因此只能查看 Top 5 分数。

## 快速开始

### 1. 准备环境

- Windows x64 和支持 AVX2 的处理器。
- Visual Studio 2026，安装「使用 C++ 的桌面开发」工作负载、Windows SDK 和 MSVC `v145` 工具集。
- 按 [第三方 SDK 目录说明](third_party/README.md) 准备 MSVC x64 依赖。Git 忽略 SDK 子目录和本地构建产物，克隆后需自行把 SDK 放到 `third_party/` 对应位置。Qt 请使用 MSVC 版。

```powershell
git clone https://github.com/Nadoric/SpatialVisionLab.git
cd SpatialVisionLab
```

| SDK 路径 | 版本 |
| --- | --- |
| `third_party/pcl/` | PCL 1.15.1，使用其配套的 Boost 1.87、VTK 9.4、Eigen、FLANN 和 Qhull |
| `third_party/open3d/` | Open3D 0.20.0，包含 oneTBB 运行时 |
| `third_party/boost/`、`third_party/vtk/` | 独立预览模块使用的 Boost 1.92、VTK 9.7.2 |
| `third_party/qt/`、`third_party/opencv/`、`third_party/openni2/` | Qt 6.12、OpenCV 5.0、OpenNI2 2.2 |

### 2. 编译并运行

| 方式 | 操作 |
| --- | --- |
| 双击启动 | 运行 [Run-SpatialVisionLab.cmd](Run-SpatialVisionLab.cmd)。如果 Release 程序尚未生成，脚本会先调用 MSBuild。 |
| Visual Studio 调试 | 打开 [SpatialVisionLab.sln](SpatialVisionLab.sln)，平台选 `x64`，配置选 `Debug` 或 `Release`，将 `SpatialVisionLab` 设为启动项目后按 `F5`。 |
| 只编译 | 运行 [Build-Release.cmd](Build-Release.cmd) 或 [Build-Debug.cmd](Build-Debug.cmd)。 |

MSBuild 将程序生成到 `bin/Release/SpatialVisionLab.exe` 或 `bin/Debug/SpatialVisionLab.exe`。启动脚本为当前进程配置 DLL 和 Qt 插件搜索路径。Visual Studio 工程通过自定义规则运行 Qt `moc`，可直接打开解决方案。

Open3D SDK 提供 Release 库。应用的 Debug 和 Release 配置都通过使用 Release 运行库的 `SpatialOpen3D.dll` 调用它，构建时会复制 `Open3D.dll` 和 `tbb12.dll`。

<details>
<summary>使用 CMake 构建</summary>

仓库预设使用 `Visual Studio 18 2026` 生成器和 `v143` 工具集。需要将 CMake 4.2 或更新版本加入 `PATH`，并安装 MSVC `v143`。预设见 [CMakePresets.json](CMakePresets.json)，生成器要求见 [CMake 文档](https://cmake.org/cmake/help/v4.2/generator/Visual%20Studio%2018%202026.html)。

```powershell
cmake --preset msvc-x64
cmake --build --preset release
ctest --test-dir build/SpatialVisionLab -C Release --output-on-failure
```

输出目录为 `build/SpatialVisionLab/Release/`。构建 Debug 时使用 `cmake --build --preset debug`，运行 CTest 时指定 `-C Debug`。

</details>

## 推荐实验

### 1. 用 PCL 去除桌面并分离物体

1. 在 PCL 工作区加载「桌面示例」，选择「RANSAC 平面分割」。
2. 设置距离阈值 `0.025`、最大迭代次数 `300`、保留平面 `0`，执行后移除桌面。
3. 执行「欧式聚类」，设置容差 `0.16`、最少点数 `80`、最多点数 `100000`。
4. 在右侧观察三个物体的辅助颜色，并在日志中查看各簇点数。每次处理使用当前结果，左侧保留原始点云。

### 2. 用 Open3D 对照滤波与配准

加载「桌面示例」，设置体素尺寸 `0.08`，与 PCL 的体素降采样结果对照。也可以加载「ICP 示例」，执行「点到点 ICP」，查看对应比例、内点 RMSE 和变换矩阵。ICP 依赖初始位姿和点云重叠程度，判断配准效果时应同时观察点云叠加和数值指标。

### 3. 从 RGB-D 图像提取目标，再投影回深度图

1. 在「OpenCV + PCL 联动」页使用内置 RGB-D 数据，选择「HSV 颜色分割」，将 H 下界设为 `170`、上界设为 `10`，提取红色目标。
2. 点击「发送至 PCL 工作区」，执行一次体素降采样。
3. 回到联动页，选择「PCL 点云 → 深度图」，比较处理前后的深度图。

Open3D 的流程相同，使用「发送至 Open3D 工作区」和「Open3D 点云 → 深度图」。相机内参、输入格式和更多练习见 [OpenCV 与 PCL 联动说明](docs/OpenCV-PCL.md)。

![OpenCV 与 PCL 联动工作区，上方对比 RGB-D 图像处理结果，下方显示三维点云](docs/images/OpenCV-PCL-preview.png)

<details>
<summary>完整算法目录</summary>

| 工作区 | 算法 |
| --- | --- |
| PCL · 滤波 | 体素降采样、Z 轴直通滤波、统计离群点滤波、半径离群点滤波 |
| PCL · 分割与特征 | RANSAC 平面分割、欧式聚类、法线与曲率、FPFH 特征 |
| PCL · 曲面 | MLS 曲面平滑、贪婪三角化 |
| PCL · 搜索与变换 | KdTree K 近邻、KdTree 半径搜索、八叉树占据体素、刚体坐标变换、ICP 精配准 |
| Open3D | 体素降采样、统计去噪、法线估计、RANSAC 平面分割、DBSCAN 聚类、点到点 ICP |
| OpenCV + PCL | RGB-D 反投影、深度中值滤波、双边保边滤波、深度阈值分割、形态学开闭运算、Canny 边缘、HSV 颜色分割、轮廓与包围框、ORB 特征、PCL 点云回投影 |

PCL 工作区还可以用「球面示例」依次练习「法线与曲率」「MLS 曲面平滑」「贪婪三角化」，最后用「导出网格」保存含三角面拓扑的 PLY。

</details>

## 数据与查看操作

- **点云**可导入含 XYZ 字段的 PCD / PLY，程序移除无效坐标。最多处理 500,000 点，MLS、FPFH、贪婪三角化限制在 100,000 点以内。距离参数与点云单位一致，毫米数据需要相应调整阈值。
- **RGB-D** 需要已经配准、尺寸一致的彩色图和单通道深度图，并填写与当前分辨率匹配的相机内参。16 位无符号深度按设置换算为米，32 位浮点深度按米读取。
- **查看**时用左键拖动旋转，中键或右键拖动平移，滚轮缩放，按 `F` 适应视图。大点云在嵌入视图中会抽样显示，计算和导出仍使用完整结果。「PCL 原生查看器」可独立打开当前点云。
- **处理与导出**支持撤销最近 8 步、恢复原始点云，以及导出二进制 XYZ 点云（PCD / PLY）或 PLY 网格。聚类辅助颜色、法线和描述子用于结果查看与分析，点云导出只写 XYZ。

## 源码导航

| 入口 | 内容 |
| --- | --- |
| [src/Algorithms.cpp](src/Algorithms.cpp) | PCL 算法、内置示例和点云读写 |
| [modules/SpatialOpen3D/SpatialOpen3D.cpp](modules/SpatialOpen3D/SpatialOpen3D.cpp) | Open3D 算法与 DLL 接口 |
| [src/RgbdAlgorithms.cpp](src/RgbdAlgorithms.cpp) | RGB-D 图像处理、反投影与 Z-buffer 深度回投影 |
| [src/RgbdPanel.cpp](src/RgbdPanel.cpp) | RGB-D 界面、参数与工作区间的数据传递 |
| [src/MainWindow.cpp](src/MainWindow.cpp)、[src/PointCloudView.cpp](src/PointCloudView.cpp) | 工作区状态、后台任务、点云预览和相机交互 |
| [src/SelfTest.cpp](src/SelfTest.cpp)、[src/CvSelfTest.cpp](src/CvSelfTest.cpp) | 算法数值、文件读写与界面自测 |

## 运行自测

先生成对应配置，并将 `cmake.exe` 加入 `PATH`，再在项目根目录运行：

```powershell
.\scripts\Test.ps1 -Configuration Release
.\scripts\Test.ps1 -Configuration Debug
```

自测以 Qt 离屏模式执行，覆盖点云处理与配准、文件读写、连续处理与撤销，以及 RGB-D 双向流程。报告写入 `artifacts/self-test-Release.txt` 与 `artifacts/self-test-Debug.txt`。

## 许可证

本项目的原创代码采用 [GNU 通用公共许可证第 3 版](LICENSE)，仅适用第 3 版，SPDX 标识为 `GPL-3.0-only`。

第三方组件继续适用各自的许可证，依赖清单见 [第三方 SDK 说明](third_party/README.md)。
