# 项目内的 Windows x64 SDK

复制项目时保留以下目录结构。构建配置会从这里查找头文件、导入库、运行时和 CMake 包配置。

| 目录 | 内容 |
| --- | --- |
| `pcl/` | PCL 1.15.1，包含其配套的 Boost 1.87、VTK 9.4、Eigen、FLANN、Qhull |
| `open3d/` | Open3D 0.20.0 C++ SDK、Open3D.dll 和 oneTBB |
| `boost/` | Boost 1.92，MSVC 14.5 x64 |
| `vtk/` | VTK 9.7.2 C++ 头文件、导入库和运行时 |
| `qt/` | Qt 6.12，MSVC x64 |
| `opencv/` | OpenCV 5.0，Windows x64 |
| `openni2/` | OpenNI2 2.2 头文件、库和 Redist |

PCL 与独立预览模块各自使用匹配版本的 Boost 和 VTK。各 SDK 自带的许可和声明保留在各自目录中。SDK 子目录由 Git 忽略，完整工作目录需要连同这些子目录一起复制。

项目使用的 Boost 1.92 功能只需头文件。独立 VTK 9.7.2 SDK 只保留 CommonCore、vtksys 导入库及其运行时。PCL 配套的 VTK 9.4 仍需保留 CMake 导入配置引用的组件。Qt 保留 Widgets 应用、CMake 导入和 Qt 生成工具需要的二进制文件；OpenCV 保留 Debug、Release 的 world 库。
