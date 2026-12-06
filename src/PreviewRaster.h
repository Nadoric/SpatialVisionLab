#pragma once

#include <cstddef>
#include <cstdint>

#ifdef PCLDEMO_PREVIEW_EXPORTS
#define PCLDEMO_PREVIEW_API __declspec(dllexport)
#else
#define PCLDEMO_PREVIEW_API __declspec(dllimport)
#endif

namespace demo
{
    struct PreviewPoint
    {
        float position[3];
        std::uint32_t color;
    };

    struct PreviewProjection
    {
        double center[3];
        double horizontal[3];
        double vertical[3];
        double depth[3];
        double offsetX;
        double offsetY;
    };

    struct PreviewRaster
    {
        std::uint32_t* pixels;
        double* depths;
        int width;
        int height;
        std::size_t rowStride;
    };

    PCLDEMO_PREVIEW_API void clearPreviewRaster(const PreviewRaster& raster);
    PCLDEMO_PREVIEW_API void drawPreviewPoints(const PreviewRaster& raster,
        const PreviewProjection& projection,
        const PreviewPoint* points,
        std::size_t count,
        std::size_t step,
        double radius);
} // namespace demo

#undef PCLDEMO_PREVIEW_API
