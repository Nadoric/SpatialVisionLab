#include "SpatialOpen3D.h"
#include <open3d/geometry/PointCloud.h>
#include <open3d/pipelines/registration/Registration.h>
#include <algorithm>
#include <cstdio>
#include <stdexcept>

namespace demo
{
    namespace
    {
        using open3d::geometry::PointCloud;
        namespace registration = open3d::pipelines::registration;

        PointCloud makeCloud(const Open3dPoint* points, std::size_t count)
        {
            PointCloud cloud;
            cloud.points_.reserve(count);
            for (std::size_t i = 0; i < count; ++i)
            {
                cloud.points_.emplace_back(points[i].x, points[i].y, points[i].z);
            }
            return cloud;
        }

        Open3dPoint copyPoint(const Eigen::Vector3d& point)
        {
            return {point.x(), point.y(), point.z()};
        }
    } // namespace

    bool runOpen3d(Open3dOperation operation,
        const Open3dPoint* source,
        std::size_t sourceCount,
        const Open3dPoint* target,
        std::size_t targetCount,
        const double* parameters,
        Open3dOutput& output) noexcept
    {
        try
        {
            auto cloud = makeCloud(source, sourceCount);
            std::shared_ptr<PointCloud> filtered;
            switch (operation)
            {
                case Open3dOperation::Voxel:
                    filtered = cloud.VoxelDownSample(parameters[0]);
                    break;
                case Open3dOperation::Statistical:
                    filtered = std::get<0>(
                        cloud.RemoveStatisticalOutliers(std::size_t(parameters[0]), parameters[1]));
                    break;
                case Open3dOperation::Normals:
                    cloud.EstimateNormals(open3d::geometry::KDTreeSearchParamHybrid(
                                              parameters[0], int(parameters[1])),
                        false);
                    cloud.OrientNormalsToAlignWithDirection(Eigen::Vector3d::UnitZ());
                    break;
                case Open3dOperation::Plane:
                {
                    const auto [plane, indices] =
                        cloud.SegmentPlane(parameters[0], 3, int(parameters[1]));
                    if (indices.empty())
                    {
                        throw std::runtime_error("Open3D did not find a plane.");
                    }
                    output.planeInliers = indices.size();
                    std::copy_n(plane.data(), 4, output.plane);
                    filtered = cloud.SelectByIndex(indices, parameters[2] < .5);
                    break;
                }
                case Open3dOperation::Dbscan:
                {
                    const auto labels =
                        cloud.ClusterDBSCAN(parameters[0], std::size_t(parameters[1]));
                    std::copy(labels.begin(), labels.end(), output.labels);
                    break;
                }
                case Open3dOperation::Icp:
                {
                    const auto fixed = makeCloud(target, targetCount);
                    const auto result = registration::RegistrationICP(cloud,
                        fixed,
                        parameters[0],
                        Eigen::Matrix4d::Identity(),
                        registration::TransformationEstimationPointToPoint(),
                        registration::ICPConvergenceCriteria(1.e-6, 1.e-6, int(parameters[1])));
                    if (result.correspondence_set_.empty())
                    {
                        throw std::runtime_error("Open3D ICP found no correspondences.");
                    }
                    output.fitness = result.fitness_;
                    output.rmse = result.inlier_rmse_;
                    std::copy_n(result.transformation_.data(), 16, output.transform);
                    cloud.Transform(result.transformation_);
                    break;
                }
            }

            const auto& result = filtered ? *filtered : cloud;
            output.count = result.points_.size();
            for (std::size_t i = 0; i < output.count; ++i)
            {
                output.points[i] = copyPoint(result.points_[i]);
                if (output.normals)
                {
                    output.normals[i] = copyPoint(result.normals_[i]);
                }
            }
            return true;
        }
        catch (const std::exception& error)
        {
            std::snprintf(output.error, sizeof(output.error), "%s", error.what());
        }
        catch (...)
        {
            std::snprintf(output.error, sizeof(output.error), "Unknown Open3D error.");
        }
        return false;
    }
} // namespace demo
