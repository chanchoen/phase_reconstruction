#ifndef INFRASTRUCTURE_SFM_VULKAN_BUNDLE_ADJUSTMENT_STATE_H_
#define INFRASTRUCTURE_SFM_VULKAN_BUNDLE_ADJUSTMENT_STATE_H_

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "domain/sfm/sfm_reconstruction.h"
#include "infrastructure/sfm/shaders/common/sparse_least_squares_contract.h"
#include "infrastructure/sfm/vulkan/levenberg_marquardt_solver_with_vulkan.h"
#include "infrastructure/sfm/vulkan/schur_complement_layout_calculator.h"
#include "infrastructure/sfm/vulkan/schur_complement_pass_with_vulkan.h"
#include "infrastructure/sfm/vulkan/sparse_least_squares_gpu_types.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::infrastructure::sfm {

class BundleAdjustmentState final : public LeastSquaresState {
 public:
  BundleAdjustmentState(const domain::sfm::SfmReconstruction& reconstruction, double huber_scale);

  bool HasTangentialDistortion() const;

  const SchurComplementTopology& topology() const override;
  void Upload(SchurComplementPassWithVulkan& pass) const override;
  double Cost() const override;
  void Move(const Eigen::VectorXd& reduced_step,
            const Eigen::Matrix<double, Eigen::Dynamic, 3>& point_steps, double damping) override;
  void Revert() override;
  void Write(domain::sfm::SfmReconstruction* reconstruction) const override;

  static constexpr std::size_t kMinTrackLength_ = 2;
  static constexpr std::size_t kCameraSlot_ = PHASE_SFM_CAMERA_STATE_SLOT;
  static constexpr std::size_t kPointSlot_ = PHASE_SFM_POINT_STATE_SLOT;
  static constexpr std::size_t kSharedSlot_ = PHASE_SFM_SHARED_STATE_SLOT;
  static constexpr std::size_t kErrorSlot_ = PHASE_SFM_ERROR_STATE_SLOT;

 private:
  struct Intrinsics {
    double focal_x = 1.0;
    double focal_y = 1.0;
    double center_x = 0.0;
    double center_y = 0.0;
    double radial = 0.0;
    double second_radial = 0.0;
    double first_tangential = 0.0;
    double second_tangential = 0.0;
    domain::frame::SparseCameraModel model = domain::frame::SparseCameraModel::kSimpleRadial;
  };

  struct Values {
    std::vector<Eigen::Quaterniond> rotations;
    std::vector<Eigen::Vector3d> translations;
    std::vector<Eigen::Vector3d> points;
    std::vector<Intrinsics> intrinsics;
  };

  static std::optional<std::string> FindInputFailure(
      const domain::sfm::SfmReconstruction& reconstruction);
  static bool IsSupportedModel(domain::frame::SparseCameraModel model);
  void ReadValues(const domain::sfm::SfmReconstruction& reconstruction);
  static Intrinsics ReadIntrinsics(const domain::frame::SparseCamera& camera);
  void Normalize();
  void UpdateErrorsAndCost();
  std::optional<Eigen::Vector2d> CalculateObservationError(std::size_t observation) const;
  void KeepPrevious();
  std::vector<GpuBundleAdjustmentCamera> CalculateCameraStates() const;
  std::vector<GpuBundleAdjustmentIntrinsics> CalculateIntrinsicsStates() const;
  std::vector<float> CalculateErrorStates() const;
  std::size_t SharedStepSize() const;
  static void MoveIntrinsics(const Eigen::VectorXd& reduced_step, Eigen::Index offset,
                             Intrinsics* intrinsics);
  static void WriteIntrinsics(const Intrinsics& intrinsics, domain::frame::SparseCamera* camera);

  static constexpr double kMinDepth_ = PHASE_SFM_MIN_DEPTH;
  static constexpr double kBehindCameraResidualPixels_ = 1000.0;
  static constexpr double kMinScale_ = 1e-12;

  static_assert(static_cast<int>(domain::frame::SparseCameraModel::kSimplePinhole) ==
                PHASE_SFM_SIMPLE_PINHOLE_MODEL);
  static_assert(static_cast<int>(domain::frame::SparseCameraModel::kPinhole) ==
                PHASE_SFM_PINHOLE_MODEL);

  double huber_scale_;
  SchurComplementLayout layout_;
  std::vector<Eigen::Vector2d> measurements_;
  Eigen::Vector3d center_ = Eigen::Vector3d::Zero();
  double scale_ = 1.0;
  Values values_;
  Values previous_;
  std::vector<Eigen::Vector2d> errors_;
  std::vector<Eigen::Vector2d> previous_errors_;
  double cost_ = 0.0;
  double previous_cost_ = 0.0;
};

}  // namespace phase::infrastructure::sfm

#endif  // INFRASTRUCTURE_SFM_VULKAN_BUNDLE_ADJUSTMENT_STATE_H_
