cmake_minimum_required(VERSION 3.24)
project(SpatialVisionLab VERSION 1.0.0 LANGUAGES C CXX)

# PCL 的 Windows 安装包由 MSVC 编译，不能与 MinGW 版 Qt 混用。
if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Use MSVC x64 and the MSVC edition of Qt.")
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
set(sdk_root "${CMAKE_CURRENT_SOURCE_DIR}/third_party")
set(PCL_DIR "${sdk_root}/pcl/cmake")
set(VTK_DIR "${sdk_root}/pcl/3rdParty/VTK/lib/cmake/vtk-9.4")
set(Boost_DIR "${sdk_root}/pcl/3rdParty/Boost/lib/cmake/Boost-1.87.0")
set(Eigen3_DIR "${sdk_root}/pcl/3rdParty/Eigen3/share/eigen3/cmake")
set(FLANN_ROOT "${sdk_root}/pcl/3rdParty/FLANN")
set(QHULL_ROOT "${sdk_root}/pcl/3rdParty/Qhull")
set(OPENNI2_ROOT "${sdk_root}/openni2")
set(OPENNI2_INCLUDE_DIR "${OPENNI2_ROOT}/Include" CACHE PATH "" FORCE)
set(OPENNI2_LIBRARY "${OPENNI2_ROOT}/Lib/OpenNI2.lib" CACHE FILEPATH "" FORCE)
set(Qt6_DIR "${sdk_root}/qt/lib/cmake/Qt6")
list(PREPEND CMAKE_PREFIX_PATH "${sdk_root}/qt")
find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent)
set(OpenCV_DIR "${sdk_root}/opencv/build")
find_package(OpenCV 5 REQUIRED CONFIG COMPONENTS core imgproc imgcodecs features photo geometry dnn)
find_package(PCL 1.15 REQUIRED COMPONENTS common io filters features search kdtree octree sample_consensus segmentation surface registration visualization)

# 独立编译预览光栅化，避免新版 SDK 的头文件进入 PCL 的编译单元。
set(PCLDEMO_PREVIEW_BOOST_ROOT "${sdk_root}/boost")
set(PCLDEMO_PREVIEW_VTK_ROOT "${sdk_root}/vtk")
set(preview_vtk_include "${PCLDEMO_PREVIEW_VTK_ROOT}/vtk-9.7.2.data/headers/vtk-9.7")
set(preview_vtk_libs
    "${PCLDEMO_PREVIEW_VTK_ROOT}/lib/vtkCommonCore-9.7.2.lib"
    "${PCLDEMO_PREVIEW_VTK_ROOT}/lib/vtksys-9.7.2.lib")
set(preview_vtk_runtime)
foreach(module IN ITEMS CommonCore fmt scn token sys loguru)
    list(APPEND preview_vtk_runtime "${PCLDEMO_PREVIEW_VTK_ROOT}/bin/vtk${module}-9.7.2.dll")
endforeach()
foreach(required_file IN ITEMS
    "${PCLDEMO_PREVIEW_BOOST_ROOT}/boost/container/small_vector.hpp"
    "${preview_vtk_include}/vtkSMPTools.h"
    ${preview_vtk_libs}
    ${preview_vtk_runtime})
    if(NOT EXISTS "${required_file}")
        message(FATAL_ERROR "Missing preview dependency: ${required_file}. Check PCLDEMO_PREVIEW_BOOST_ROOT and PCLDEMO_PREVIEW_VTK_ROOT.")
    endif()
endforeach()

add_library(PreviewRaster SHARED src/PreviewRaster.cpp src/PreviewRaster.h)
set_target_properties(PreviewRaster PROPERTIES AUTOMOC OFF AUTORCC OFF)
target_include_directories(PreviewRaster PRIVATE
    "${PCLDEMO_PREVIEW_BOOST_ROOT}"
    "$<$<CONFIG:Release>:${preview_vtk_include}>")
target_compile_definitions(PreviewRaster PRIVATE
    NOMINMAX BOOST_ALL_NO_LIB PCLDEMO_PREVIEW_EXPORTS "$<$<CONFIG:Release>:PCLDEMO_EXTERNAL_VTK>")
target_compile_options(PreviewRaster PRIVATE /utf-8)

set(Open3D_DIR "${sdk_root}/open3d/CMake")
find_package(Open3D 0.20.0 EXACT CONFIG REQUIRED)
add_library(SpatialOpen3D SHARED modules/SpatialOpen3D/SpatialOpen3D.cpp modules/SpatialOpen3D/SpatialOpen3D.h)
set_target_properties(SpatialOpen3D PROPERTIES
    AUTOMOC OFF AUTORCC OFF MSVC_RUNTIME_LIBRARY MultiThreadedDLL)
target_compile_definitions(SpatialOpen3D PRIVATE
    NOMINMAX SPATIAL_OPEN3D_EXPORTS _ITERATOR_DEBUG_LEVEL=0 NDEBUG)
target_compile_options(SpatialOpen3D PRIVATE /utf-8 /U_DEBUG)
target_link_libraries(SpatialOpen3D PRIVATE Open3D::Open3D)
add_custom_command(TARGET SpatialOpen3D POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "$<TARGET_FILE:Open3D::Open3D>" "$<TARGET_FILE:Open3D::tbb>"
        "$<TARGET_FILE_DIR:SpatialOpen3D>"
    VERBATIM)

add_executable(SpatialVisionLab WIN32
    resources/SpatialVisionLab.rc resources/SpatialVisionLab.qrc
    src/main.cpp src/Algorithms.cpp src/Algorithms.h
    src/PointCloudView.cpp src/PointCloudView.h
    src/MainWindow.cpp src/MainWindow.h src/SelfTest.cpp src/SelfTest.h
    src/YoloPanel.cpp src/YoloPanel.h
    src/RgbdAlgorithms.cpp src/RgbdAlgorithms.h src/RgbdPanel.cpp src/RgbdPanel.h src/CvSelfTest.cpp)
target_include_directories(SpatialVisionLab PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/resources")
target_include_directories(SpatialVisionLab SYSTEM PRIVATE ${PCL_INCLUDE_DIRS})
target_include_directories(SpatialVisionLab SYSTEM PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_directories(SpatialVisionLab PRIVATE ${PCL_LIBRARY_DIRS})
target_link_libraries(PreviewRaster PRIVATE "$<$<CONFIG:Release>:${preview_vtk_libs}>")
target_link_libraries(SpatialVisionLab PRIVATE PreviewRaster SpatialOpen3D Qt6::Widgets Qt6::Concurrent ${PCL_LIBRARIES} ${OpenCV_LIBS})
foreach(runtime IN LISTS preview_vtk_runtime)
    add_custom_command(TARGET PreviewRaster POST_BUILD
        COMMAND "$<$<CONFIG:Release>:${CMAKE_COMMAND}>"
            -E copy_if_different "${runtime}" "$<TARGET_FILE_DIR:PreviewRaster>"
        VERBATIM)
endforeach()
target_compile_options(SpatialVisionLab PRIVATE /utf-8 /bigobj /arch:AVX2 /W3 ${PCL_COMPILE_OPTIONS})
target_compile_definitions(SpatialVisionLab PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN ${PCL_DEFINITIONS})
set_target_properties(SpatialVisionLab PROPERTIES VS_DEBUGGER_ENVIRONMENT
    "PATH=${sdk_root}/opencv/build/x64/vc16/bin;${sdk_root}/pcl/bin;${sdk_root}/pcl/3rdParty/VTK/bin;${sdk_root}/pcl/3rdParty/FLANN/bin;${sdk_root}/pcl/3rdParty/Qhull/bin;${sdk_root}/openni2/Redist;${sdk_root}/qt/bin;%PATH%")
if(COMMAND vtk_module_autoinit)
    set(demo_vtk_modules ${PCL_LIBRARIES})
    list(FILTER demo_vtk_modules INCLUDE REGEX "^VTK::")
    vtk_module_autoinit(TARGETS SpatialVisionLab MODULES ${demo_vtk_modules})
endif()
include(CTest)
if(BUILD_TESTING)
    add_test(NAME pcl_algorithms_and_ui COMMAND SpatialVisionLab --self-test --report "${CMAKE_BINARY_DIR}/self-test-$<CONFIG>.txt")
    set_tests_properties(pcl_algorithms_and_ui PROPERTIES TIMEOUT 180)
    set_tests_properties(pcl_algorithms_and_ui PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM_PLUGIN_PATH=${sdk_root}/qt/plugins/platforms"
        ENVIRONMENT_MODIFICATION "PATH=set:$ENV{SystemRoot}/System32;PATH=path_list_prepend:${sdk_root}/opencv/build/x64/vc16/bin;PATH=path_list_prepend:${sdk_root}/pcl/bin;PATH=path_list_prepend:${sdk_root}/pcl/3rdParty/VTK/bin;PATH=path_list_prepend:${sdk_root}/pcl/3rdParty/FLANN/bin;PATH=path_list_prepend:${sdk_root}/pcl/3rdParty/Qhull/bin;PATH=path_list_prepend:${sdk_root}/openni2/Redist;PATH=path_list_prepend:${sdk_root}/qt/bin")
endif()
