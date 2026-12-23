#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_VIEW_GRAPH_ROTATION_CALCULATOR_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_VIEW_GRAPH_ROTATION_CALCULATOR_H_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "domain/sfm/view_graph.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class ViewGraphRotations {
 public:
  const std::vector<Eigen::Matrix3d>& rotations_camera_from_world() const;
  std::vector<Eigen::Matrix3d>& rotations_camera_from_world();
  void set_rotations_camera_from_world(
      const std::vector<Eigen::Matrix3d>& rotations_camera_from_world);
  const std::vector<std::uint8_t>& is_registered() const;
  std::vector<std::uint8_t>& is_registered();
  void set_is_registered(const std::vector<std::uint8_t>& is_registered);
  const std::vector<std::uint8_t>& is_valid_pair() const;
  std::vector<std::uint8_t>& is_valid_pair();
  void set_is_valid_pair(const std::vector<std::uint8_t>& is_valid_pair);

 private:
  std::vector<Eigen::Matrix3d> rotations_camera_from_world_;
  std::vector<std::uint8_t> is_registered_;
  std::vector<std::uint8_t> is_valid_pair_;
};

class ViewGraphRotationCalculator {
 public:
  static ViewGraphRotations Run(const domain::sfm::ViewGraph& graph);

 private:
  static std::vector<std::uint8_t> ReadPairValidity(const domain::sfm::ViewGraph& graph);
  static std::vector<std::uint8_t> RestrictToLargestComponent(
      const domain::sfm::ViewGraph& graph, std::vector<std::uint8_t>* is_valid_pair);
  static void RejectInconsistentPairs(const domain::sfm::ViewGraph& graph,
                                      const std::vector<Eigen::Matrix3d>& rotations,
                                      std::vector<std::uint8_t>* is_valid_pair);

  static constexpr std::size_t kRoundCount_ = 2;
  static constexpr double kMaxRotationErrorDegrees_ = 10.0;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_VIEW_GRAPH_ROTATION_CALCULATOR_H_
