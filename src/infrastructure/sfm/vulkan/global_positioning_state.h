#ifndef INFRASTRUCTURE_SFM_VULKAN_GLOBAL_POSITIONING_STATE_H_
#define INFRASTRUCTURE_SFM_VULKAN_GLOBAL_POSITIONING_STATE_H_

#include <cstddef>
#include <vector>

#include "domain/sfm/sfm_reconstruction.h"
#include "infrastructure/sfm/shaders/common/sparse_least_squares_contract.h"
#include "infrastructure/sfm/vulkan/levenberg_marquardt_solver_with_vulkan.h"
#include "infrastructure/sfm/vulkan/schur_complement_layout_calculator.h"
#include "infrastructure/sfm/vulkan/schur_complement_pass_with_vulkan.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::infrastructure::sfm {

class GlobalPositioningState final : public LeastSquaresState {
 public:
  GlobalPositioningState(const domain::sfm::SfmReconstruction& reconstruction, double huber_scale);

  const SchurComplementTopology& topology() const override;
  void Upload(SchurComplementPassWithVulkan& pass) const override;
  double Cost() const override;
  void Move(const Eigen::VectorXd& reduced_step,
            const Eigen::Matrix<double, Eigen::Dynamic, 3>& point_steps, double damping) override;
  void Revert() override;
  void Write(domain::sfm::SfmReconstruction* reconstruction) const override;

  static constexpr std::size_t kMinTrackLength_ = 3;
  static constexpr std::size_t kCenterSlot_ = PHASE_SFM_CAMERA_STATE_SLOT;
  static constexpr std::size_t kPointSlot_ = PHASE_SFM_POINT_STATE_SLOT;
  static constexpr std::size_t kScaleSlot_ = PHASE_SFM_SHARED_STATE_SLOT;
  static constexpr std::size_t kErrorSlot_ = PHASE_SFM_ERROR_STATE_SLOT;

 private:
  struct Values {
    std::vector<Eigen::Vector3d> centers;
    std::vector<Eigen::Vector3d> points;
    std::vector<double> scales;
  };

  void ReadValues(const domain::sfm::SfmReconstruction& reconstruction,
                  const Eigen::Matrix<double, Eigen::Dynamic, 2>& rays);
  void UpdateErrorsAndCost();
  void KeepPrevious();
  void MoveScales(const Eigen::VectorXd& reduced_step,
                  const Eigen::Matrix<double, Eigen::Dynamic, 3>& point_steps, double damping);

  double huber_scale_;
  SchurComplementLayout layout_;
  std::vector<Eigen::Vector3d> directions_;
  Values values_;
  Values previous_;
  std::vector<Eigen::Vector3d> errors_;
  std::vector<Eigen::Vector3d> previous_errors_;
  double cost_ = 0.0;
  double previous_cost_ = 0.0;
};

}  // namespace phase::infrastructure::sfm

#endif  // INFRASTRUCTURE_SFM_VULKAN_GLOBAL_POSITIONING_STATE_H_
