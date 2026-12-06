#include "PreviewRaster.h"
#include <boost/container/small_vector.hpp>
#include <boost/version.hpp>
#ifdef PCLDEMO_EXTERNAL_VTK
#include <vtkSMPTools.h>
#endif
#include <algorithm>
#include <cmath>
#include <limits>

static_assert(BOOST_VERSION >= 109200, "PreviewRaster requires Boost 1.92 or newer");

namespace demo
{
    void clearPreviewRaster(const PreviewRaster& raster)
    {
        auto clearRows = [&](int first, int last)
        {
            const auto firstRow = std::size_t(first);
            const auto lastRow = std::size_t(last);
            std::fill(raster.pixels + firstRow * raster.rowStride,
                raster.pixels + lastRow * raster.rowStride,
                0);
            std::fill(raster.depths + firstRow * raster.width,
                raster.depths + lastRow * raster.width,
                -std::numeric_limits<double>::infinity());
        };

#ifdef PCLDEMO_EXTERNAL_VTK
        // 大视口按行分工，每个线程写入独立区域；小视口直接清理，省去调度开销。
        if (std::size_t(raster.width) * raster.height >= 1024 * 1024)
        {
            static const bool parallel = []
            {
                if (!vtkSMPTools::SetBackend("STDThread"))
                {
                    return false;
                }
                vtkSMPTools::Initialize(4);
                return true;
            }();
            if (parallel)
            {
                vtkSMPTools::For(0,
                    raster.height,
                    std::max(1, raster.height / 4),
                    [&](vtkIdType first, vtkIdType last)
                    {
                        clearRows(int(first), int(last));
                    });
                return;
            }
        }
#endif
        clearRows(0, raster.height);
    }

    void drawPreviewPoints(const PreviewRaster& raster,
        const PreviewProjection& projection,
        const PreviewPoint* points,
        std::size_t count,
        std::size_t step,
        double radius)
    {
        // 圆形点按行保存半宽，常用点径直接使用内联存储，高 DPI 时容器可自动扩展。
        boost::container::small_vector<int, 25> halfWidths;
        const int extent = int(std::floor(radius));
        for (int y = -extent; y <= extent; ++y)
        {
            halfWidths.push_back(int(std::sqrt(radius * radius - double(y) * y)));
        }
        const auto* spans = halfWidths.data();

        for (std::size_t i = 0; i < count; i += step)
        {
            const auto& point = points[i];
            const double x = double(point.position[0]) - projection.center[0];
            const double y = double(point.position[1]) - projection.center[1];
            const double z = double(point.position[2]) - projection.center[2];
            const auto dot = [&](const double* axis)
            {
                return axis[0] * x + axis[1] * y + axis[2] * z;
            };
            const double screenX = projection.offsetX + dot(projection.horizontal);
            const double screenY = projection.offsetY + dot(projection.vertical);
            if (!(screenX >= -extent - .5 && screenX < raster.width + extent &&
                    screenY >= -extent - .5 && screenY < raster.height + extent))
            {
                continue;
            }
            const double depth = dot(projection.depth);
            const int centerX = int(screenX >= 0. ? screenX + .5 : screenX - .5);
            const int centerY = int(screenY >= 0. ? screenY + .5 : screenY - .5);
            const int firstRow = std::max(0, centerY - extent);
            const int lastRow = std::min(raster.height - 1, centerY + extent);
            for (int row = firstRow; row <= lastRow; ++row)
            {
                const int halfWidth = spans[row - centerY + extent];
                const int firstColumn = std::max(0, centerX - halfWidth);
                const int lastColumn = std::min(raster.width - 1, centerX + halfWidth);
                auto* pixels = raster.pixels + std::size_t(row) * raster.rowStride;
                auto* depths = raster.depths + std::size_t(row) * raster.width;
                for (int column = firstColumn; column <= lastColumn; ++column)
                {
                    if (depth >= depths[column])
                    {
                        depths[column] = depth;
                        pixels[column] = point.color;
                    }
                }
            }
        }
    }
} // namespace demo
