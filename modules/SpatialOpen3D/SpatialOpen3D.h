#pragma once

#include <cstddef>

#ifdef SPATIAL_OPEN3D_EXPORTS
#define OPEN3D_DEMO_API __declspec(dllexport)
#else
#define OPEN3D_DEMO_API __declspec(dllimport)
#endif

namespace demo
{
    enum class Open3dOperation
    {
        Voxel,
        Statistical,
        Normals,
        Plane,
        Dbscan,
        Icp
    };

    struct Open3dPoint
    {
        double x;
        double y;
        double z;
    };

    struct Open3dOutput
    {
        // 缓冲区由调用方提供，容量均为输入点数。
        Open3dPoint* points;
        Open3dPoint* normals;
        int* labels;
        std::size_t count;
        std::size_t planeInliers;
        double plane[4];
        double transform[16];
        double fitness;
        double rmse;
        char error[512];
    };

    // DLL 边界只传普通数据，避免混用两边的 Eigen、STL 和运行库。
    OPEN3D_DEMO_API bool runOpen3d(Open3dOperation operation,
        const Open3dPoint* source,
        std::size_t sourceCount,
        const Open3dPoint* target,
        std::size_t targetCount,
        const double* parameters,
        Open3dOutput& output) noexcept;
} // namespace demo

#undef OPEN3D_DEMO_API
