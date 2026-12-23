#include "infrastructure/sfm/vulkan/global_positioning_state.h"

#include <algorithm>
#include <optional>
#include <stdexcept>

#include "core/geometry/optimization/huber_loss_calculator.h"
#include "core/geometry/structure_from_motion/observation_ray_calculator.h"
#include "infrastructure/sfm/vulkan/float_state_converter.h"
#include "infrastructure/sfm/vulkan/robust_cost_calculator.h"
#include "infrastructure/sfm/vulkan/sparse_least_squares_kernels.h"
#include "wrapped_external/tbb_include.h"

namespace phase::infrastructure::sfm {

GlobalPositioningState::GlobalPositioningState(const domain::sfm::SfmReconstruction& reconstruction,
                                               double huber_scale)
    : huber_scale_(huber_scale),
      layout_(SchurComplementLayoutCalculator::Run(reconstruction, kMinTrackLength_)) {
  layout_.topology().camera_shared().assign(layout_.topology().CameraCount(), 0);
  layout_.topology().set_shared_count(1);
  const std::optional<Eigen::Matrix<double, Eigen::Dynamic, 2>> rays =
      core::geometry::ObservationRayCalculator::Run(reconstruction);
  if (!rays) {
    throw std::invalid_argument("Global positioning does not support this camera model.");
  }
  ReadValues(reconstruction, *rays);
  UpdateErrorsAndCost();
  KeepPrevious();
}

void GlobalPositioningState::ReadValues(const domain::sfm::SfmReconstruction& reconstruction,
                                        const Eigen::Matrix<double, Eigen::Dynamic, 2>& rays) {
  for (const std::size_t image : layout_.image_of_camera()) {
    values_.centers.push_back(-reconstruction.rotations_camera_from_world()[image].transpose() *
                              reconstruction.translations_camera_from_world()
                                  .row(static_cast<Eigen::Index>(image))
                                  .transpose());
  }
  for (const std::size_t track : layout_.track_of_point()) {
    values_.points.push_back(
        reconstruction.point_positions().row(static_cast<Eigen::Index>(track)).transpose());
  }
  for (const std::uint32_t observation : layout_.observation_of_slot()) {
    const std::uint32_t image = reconstruction.tracks().image_indices()[observation];
    directions_.push_back(
        reconstruction.rotations_camera_from_world()[image].transpose() *
        Eigen::Vector3d(rays(observation, 0), rays(observation, 1), 1.0).normalized());
  }
  values_.scales.assign(directions_.size(), 1.0);
}

void GlobalPositioningState::UpdateErrorsAndCost() {
  const std::size_t observation_count = directions_.size();
  const std::vector<std::uint32_t>& cameras = layout_.topology().observation_cameras();
  const std::vector<std::uint32_t>& points = layout_.topology().observation_points();
  errors_.resize(observation_count);
  std::vector<double> squared_errors(observation_count);
  tbb::parallel_for(std::size_t{0}, observation_count,
                    [this, &cameras, &points, &squared_errors](std::size_t observation) {
                      errors_[observation] =
                          directions_[observation] -
                          values_.scales[observation] * (values_.points[points[observation]] -
                                                         values_.centers[cameras[observation]]);
                      squared_errors[observation] = errors_[observation].squaredNorm();
                    });
  cost_ = RobustCostCalculator::Run(squared_errors, huber_scale_);
}

void GlobalPositioningState::KeepPrevious() {
  previous_ = values_;
  previous_errors_ = errors_;
  previous_cost_ = cost_;
}

const SchurComplementTopology& GlobalPositioningState::topology() const {
  return layout_.topology();
}

void GlobalPositioningState::Upload(SchurComplementPassWithVulkan& pass) const {
  pass.UploadState(kCenterSlot_, FloatStateConverter::Run(values_.centers));
  pass.UploadState(kPointSlot_, FloatStateConverter::Run(values_.points));
  pass.UploadState(kScaleSlot_, std::vector<float>(values_.scales.begin(), values_.scales.end()));
  pass.UploadState(kErrorSlot_, FloatStateConverter::Run(errors_));
}

double GlobalPositioningState::Cost() const {
  return cost_;
}

void GlobalPositioningState::Move(const Eigen::VectorXd& reduced_step,
                                  const Eigen::Matrix<double, Eigen::Dynamic, 3>& point_steps,
                                  double damping) {
  KeepPrevious();
  MoveScales(reduced_step, point_steps, damping);
  const Eigen::Index camera_size = SparseLeastSquaresKernels::kGlobalPositioningCameraSize_;
  for (std::size_t camera = 0; camera < values_.centers.size(); ++camera) {
    values_.centers[camera] +=
        reduced_step.segment<3>(static_cast<Eigen::Index>(camera) * camera_size);
  }
  for (std::size_t point = 0; point < values_.points.size(); ++point) {
    values_.points[point] += point_steps.row(static_cast<Eigen::Index>(point)).transpose();
  }
  UpdateErrorsAndCost();
}

void GlobalPositioningState::MoveScales(const Eigen::VectorXd& reduced_step,
                                        const Eigen::Matrix<double, Eigen::Dynamic, 3>& point_steps,
                                        double damping) {
  const std::vector<std::uint32_t>& cameras = layout_.topology().observation_cameras();
  const std::vector<std::uint32_t>& points = layout_.topology().observation_points();
  const Eigen::Index camera_size = SparseLeastSquaresKernels::kGlobalPositioningCameraSize_;
  for (std::size_t observation = 0; observation < directions_.size(); ++observation) {
    const Eigen::Vector3d offset =
        previous_.points[points[observation]] - previous_.centers[cameras[observation]];
    const Eigen::Vector3d& error = previous_errors_[observation];
    const double weight =
        core::geometry::HuberLossCalculator::Run(error.squaredNorm(), huber_scale_).weight();
    const double damped_curvature =
        std::max(weight * offset.squaredNorm(), LevenbergMarquardtSolverWithVulkan::kMinDiagonal_) *
        (1.0 + damping);
    const Eigen::Vector3d moved =
        error + previous_.scales[observation] *
                    (reduced_step.segment<3>(static_cast<Eigen::Index>(cameras[observation]) *
                                             camera_size) -
                     point_steps.row(points[observation]).transpose());
    values_.scales[observation] += weight * offset.dot(moved) / damped_curvature;
  }
}

void GlobalPositioningState::Revert() {
  values_ = previous_;
  errors_ = previous_errors_;
  cost_ = previous_cost_;
}

void GlobalPositioningState::Write(domain::sfm::SfmReconstruction* reconstruction) const {
  for (std::size_t camera = 0; camera < values_.centers.size(); ++camera) {
    const std::size_t image = layout_.image_of_camera()[camera];
    reconstruction->translations_camera_from_world().row(static_cast<Eigen::Index>(image)) =
        (-reconstruction->rotations_camera_from_world()[image] * values_.centers[camera])
            .transpose();
  }
  for (std::size_t point = 0; point < values_.points.size(); ++point) {
    reconstruction->point_positions().row(static_cast<Eigen::Index>(
        layout_.track_of_point()[point])) = values_.points[point].transpose();
  }
}

}  // namespace phase::infrastructure::sfm
