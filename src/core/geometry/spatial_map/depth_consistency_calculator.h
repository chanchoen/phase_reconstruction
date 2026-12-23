#ifndef CORE_GEOMETRY_SPATIAL_MAP_DEPTH_CONSISTENCY_CALCULATOR_H_
#define CORE_GEOMETRY_SPATIAL_MAP_DEPTH_CONSISTENCY_CALCULATOR_H_

#include <cstddef>
#include <optional>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/pinhole_camera.h"

namespace phase::core::geometry {

class DepthAgreement {
 public:
  const Eigen::MatrixXi& agreement_counts() const;
  Eigen::MatrixXi& agreement_counts();
  void set_agreement_counts(const Eigen::MatrixXi& agreement_counts);
  const Eigen::MatrixXi& conflict_counts() const;
  Eigen::MatrixXi& conflict_counts();
  void set_conflict_counts(const Eigen::MatrixXi& conflict_counts);
  const Eigen::MatrixXi& occlusion_counts() const;
  Eigen::MatrixXi& occlusion_counts();
  void set_occlusion_counts(const Eigen::MatrixXi& occlusion_counts);

 private:
  Eigen::MatrixXi agreement_counts_;
  Eigen::MatrixXi conflict_counts_;
  Eigen::MatrixXi occlusion_counts_;
};

class DepthConsistencyCalculator {
 public:
  static std::optional<DepthAgreement> Run(const std::vector<Eigen::MatrixXf>& depths,
                                           const std::vector<domain::frame::PinholeCamera>& cameras,
                                           std::size_t view_index,
                                           const std::vector<std::size_t>& neighbor_indices);

  static constexpr float kRelativeTolerance_ = 0.03f;

 private:
  static bool IsValidInput(const std::vector<Eigen::MatrixXf>& depths,
                           const std::vector<domain::frame::PinholeCamera>& cameras,
                           std::size_t view_index);
  static bool IsUsable(const Eigen::MatrixXf& depth, const domain::frame::PinholeCamera& camera);
  static void AccumulateAgreement(const Eigen::MatrixXf& depth,
                                  const domain::frame::PinholeCamera& camera,
                                  const Eigen::MatrixXf& other_depth,
                                  const domain::frame::PinholeCamera& other_camera,
                                  DepthAgreement* agreement);
  static void AccumulateOcclusion(const Eigen::MatrixXf& depth,
                                  const domain::frame::PinholeCamera& camera,
                                  const Eigen::MatrixXf& other_depth,
                                  const domain::frame::PinholeCamera& other_camera,
                                  DepthAgreement* agreement);
  static Eigen::MatrixXf CalculateNearestDepths(const Eigen::MatrixXf& depth,
                                                const domain::frame::PinholeCamera& camera,
                                                const Eigen::MatrixXf& other_depth,
                                                const domain::frame::PinholeCamera& other_camera);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SPATIAL_MAP_DEPTH_CONSISTENCY_CALCULATOR_H_
