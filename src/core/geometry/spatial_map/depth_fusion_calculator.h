#ifndef CORE_GEOMETRY_SPATIAL_MAP_DEPTH_FUSION_CALCULATOR_H_
#define CORE_GEOMETRY_SPATIAL_MAP_DEPTH_FUSION_CALCULATOR_H_

#include <cstddef>
#include <optional>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/pinhole_camera.h"

namespace phase::core::geometry {

class DepthFusionCalculator {
 public:
  static std::optional<Eigen::MatrixXf> Run(
      const Eigen::MatrixXf& positions, const Eigen::MatrixXf& normals,
      const Eigen::VectorXi& view_indices, const std::vector<Eigen::MatrixXf>& depths,
      const std::vector<domain::frame::PinholeCamera>& cameras,
      const std::vector<std::vector<std::size_t>>& neighbor_indices);

 private:
  static constexpr float kMaxRelativeDifference_ = 0.1f;
  static constexpr float kMinIncidenceCosine_ = 0.3f;

  static bool IsValidInput(const Eigen::MatrixXf& positions, const Eigen::MatrixXf& normals,
                           const Eigen::VectorXi& view_indices,
                           const std::vector<Eigen::MatrixXf>& depths,
                           const std::vector<domain::frame::PinholeCamera>& cameras,
                           const std::vector<std::vector<std::size_t>>& neighbor_indices);
  static void FuseRows(const Eigen::MatrixXf& positions, const Eigen::MatrixXf& normals,
                       const Eigen::VectorXi& view_indices,
                       const std::vector<Eigen::MatrixXf>& depths,
                       const std::vector<domain::frame::PinholeCamera>& cameras,
                       const std::vector<std::vector<std::size_t>>& neighbor_indices,
                       Eigen::Index row_begin, Eigen::Index row_end, Eigen::MatrixXf* fused);
  static float CalculateNormalShift(const Eigen::Vector3f& position, const Eigen::Vector3f& normal,
                                    std::size_t view_index,
                                    const std::vector<Eigen::MatrixXf>& depths,
                                    const std::vector<domain::frame::PinholeCamera>& cameras,
                                    const std::vector<std::size_t>& neighbors);
  static std::optional<float> CalculateNormalOffset(const Eigen::Vector3f& position,
                                                    const Eigen::Vector3f& normal,
                                                    const Eigen::MatrixXf& depth,
                                                    const domain::frame::PinholeCamera& camera);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SPATIAL_MAP_DEPTH_FUSION_CALCULATOR_H_
