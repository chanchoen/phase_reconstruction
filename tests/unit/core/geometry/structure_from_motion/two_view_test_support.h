#ifndef TEST_UNIT_CORE_GEOMETRY_STRUCTURE_FROM_MOTION_TWO_VIEW_TEST_SUPPORT_H_
#define TEST_UNIT_CORE_GEOMETRY_STRUCTURE_FROM_MOTION_TWO_VIEW_TEST_SUPPORT_H_

#include <cstdint>
#include <random>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry::test_support {

struct TwoViewPoints {
  Eigen::Matrix<double, Eigen::Dynamic, 2> first;
  Eigen::Matrix<double, Eigen::Dynamic, 2> second;
};

inline Eigen::Vector2d ProjectToPixels(const Eigen::Matrix3d& rotation,
                                       const Eigen::Vector3d& translation,
                                       const Eigen::Vector3d& point) {
  const Eigen::Vector3d in_camera = rotation * point + translation;
  return Eigen::Vector2d(700.0 * in_camera.x() / in_camera.z() + 480.0,
                         700.0 * in_camera.y() / in_camera.z() + 360.0);
}

inline TwoViewPoints MakeTwoViewPoints(Eigen::Index point_count, bool is_planar,
                                       std::uint32_t seed) {
  std::mt19937 generator(seed);
  std::uniform_real_distribution<double> unit(-1.0, 1.0);
  const Eigen::Matrix3d rotation = (Eigen::AngleAxisd(0.12, Eigen::Vector3d::UnitY()) *
                                    Eigen::AngleAxisd(-0.05, Eigen::Vector3d::UnitX()))
                                       .toRotationMatrix();
  const Eigen::Vector3d translation(-0.6, 0.1, 0.15);
  TwoViewPoints points;
  points.first.resize(point_count, 2);
  points.second.resize(point_count, 2);
  for (Eigen::Index point = 0; point < point_count; ++point) {
    const double depth = is_planar ? 5.0 : 5.0 + 1.5 * unit(generator);
    const double height = 1.1 * unit(generator);
    const double width = 1.5 * unit(generator);
    const Eigen::Vector3d world(width, height, depth);
    points.first.row(point) =
        ProjectToPixels(Eigen::Matrix3d::Identity(), Eigen::Vector3d::Zero(), world).transpose();
    points.second.row(point) = ProjectToPixels(rotation, translation, world).transpose();
  }
  return points;
}

inline void ReplaceWithOutliers(Eigen::Index first_outlier, std::uint32_t seed,
                                TwoViewPoints* points) {
  std::mt19937 generator(seed);
  std::uniform_real_distribution<double> unit(0.0, 1.0);
  for (Eigen::Index point = first_outlier; point < points->second.rows(); ++point) {
    const double row = 720.0 * unit(generator);
    const double column = 960.0 * unit(generator);
    points->second.row(point) = Eigen::RowVector2d(column, row);
  }
}

inline double EpipolarResidual(const Eigen::Matrix3d& fundamental, const TwoViewPoints& points,
                               Eigen::Index point) {
  const Eigen::Vector3d first(points.first(point, 0), points.first(point, 1), 1.0);
  const Eigen::Vector3d second(points.second(point, 0), points.second(point, 1), 1.0);
  const Eigen::Vector3d line = fundamental * first;
  return std::abs(second.dot(line)) / line.head<2>().norm();
}

}  // namespace phase::core::geometry::test_support

#endif  // TEST_UNIT_CORE_GEOMETRY_STRUCTURE_FROM_MOTION_TWO_VIEW_TEST_SUPPORT_H_
