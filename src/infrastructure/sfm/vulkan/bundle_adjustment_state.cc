#include "infrastructure/sfm/vulkan/bundle_adjustment_state.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "core/geometry/image/sparse_camera_distortion_calculator.h"
#include "infrastructure/sfm/vulkan/float_state_converter.h"
#include "infrastructure/sfm/vulkan/robust_cost_calculator.h"
#include "infrastructure/sfm/vulkan/sparse_least_squares_kernels.h"
#include "wrapped_external/tbb_include.h"

namespace phase::infrastructure::sfm {

BundleAdjustmentState::BundleAdjustmentState(const domain::sfm::SfmReconstruction& reconstruction,
                                             double huber_scale)
    : huber_scale_(huber_scale),
      layout_(SchurComplementLayoutCalculator::Run(reconstruction, kMinTrackLength_)) {
  const std::optional<std::string> failure = FindInputFailure(reconstruction);
  if (failure.has_value()) {
    throw std::invalid_argument(*failure);
  }
  ReadValues(reconstruction);
  Normalize();
  UpdateErrorsAndCost();
  KeepPrevious();
}

std::optional<std::string> BundleAdjustmentState::FindInputFailure(
    const domain::sfm::SfmReconstruction& reconstruction) {
  for (const auto& camera : reconstruction.cameras()) {
    if (!IsSupportedModel(camera.model())) {
      return "Bundle adjustment supports the SIMPLE_PINHOLE, PINHOLE, SIMPLE_RADIAL and OPENCV "
             "models.";
    }
    if ((camera.model() == domain::frame::SparseCameraModel::kOpencv) !=
        (reconstruction.cameras().front().model() == domain::frame::SparseCameraModel::kOpencv)) {
      return "Bundle adjustment does not mix the OPENCV model with other camera models.";
    }
  }
  return std::nullopt;
}

bool BundleAdjustmentState::IsSupportedModel(domain::frame::SparseCameraModel model) {
  return model == domain::frame::SparseCameraModel::kSimplePinhole ||
         model == domain::frame::SparseCameraModel::kSimpleRadial ||
         model == domain::frame::SparseCameraModel::kPinhole ||
         model == domain::frame::SparseCameraModel::kOpencv;
}

void BundleAdjustmentState::ReadValues(const domain::sfm::SfmReconstruction& reconstruction) {
  for (const std::size_t image : layout_.image_of_camera()) {
    values_.rotations.emplace_back(reconstruction.rotations_camera_from_world()[image]);
    values_.translations.push_back(reconstruction.translations_camera_from_world()
                                       .row(static_cast<Eigen::Index>(image))
                                       .transpose());
  }
  for (const std::size_t track : layout_.track_of_point()) {
    values_.points.push_back(
        reconstruction.point_positions().row(static_cast<Eigen::Index>(track)).transpose());
  }
  for (const auto& camera : reconstruction.cameras()) {
    values_.intrinsics.push_back(ReadIntrinsics(camera));
  }
  for (const std::uint32_t observation : layout_.observation_of_slot()) {
    measurements_.emplace_back(reconstruction.tracks().positions()(observation, 0),
                               reconstruction.tracks().positions()(observation, 1));
  }
}

BundleAdjustmentState::Intrinsics BundleAdjustmentState::ReadIntrinsics(
    const domain::frame::SparseCamera& camera) {
  const std::vector<double>& params = camera.params();
  const std::size_t focal_count = camera.FocalCount();
  const domain::frame::LensDistortion distortion =
      core::geometry::SparseCameraDistortionCalculator::Run(camera);
  Intrinsics intrinsics;
  intrinsics.model = camera.model();
  intrinsics.focal_x = params[0];
  intrinsics.focal_y = params[focal_count - 1];
  intrinsics.center_x = params[focal_count];
  intrinsics.center_y = params[focal_count + 1];
  intrinsics.radial = distortion.k1();
  intrinsics.second_radial = distortion.k2();
  intrinsics.first_tangential = distortion.p1();
  intrinsics.second_tangential = distortion.p2();
  return intrinsics;
}

void BundleAdjustmentState::Normalize() {
  if (values_.points.empty()) {
    return;
  }
  Eigen::Vector3d sum = Eigen::Vector3d::Zero();
  for (const auto& point : values_.points) {
    sum += point;
  }
  center_ = sum / static_cast<double>(values_.points.size());
  double distance_sum = 0.0;
  for (const auto& point : values_.points) {
    distance_sum += (point - center_).norm();
  }
  scale_ = std::max(distance_sum / static_cast<double>(values_.points.size()), kMinScale_);
  for (auto& point : values_.points) {
    point = (point - center_) / scale_;
  }
  for (std::size_t camera = 0; camera < values_.rotations.size(); ++camera) {
    values_.translations[camera] =
        (values_.translations[camera] + values_.rotations[camera] * center_) / scale_;
  }
}

void BundleAdjustmentState::UpdateErrorsAndCost() {
  const std::size_t observation_count = measurements_.size();
  errors_.resize(observation_count);
  std::vector<double> squared_errors(observation_count);
  tbb::parallel_for(
      std::size_t{0}, observation_count, [this, &squared_errors](std::size_t observation) {
        const std::optional<Eigen::Vector2d> error = CalculateObservationError(observation);
        errors_[observation] = error.value_or(Eigen::Vector2d::Zero());
        squared_errors[observation] =
            error ? error->squaredNorm()
                  : kBehindCameraResidualPixels_ * kBehindCameraResidualPixels_;
      });
  cost_ = RobustCostCalculator::Run(squared_errors, huber_scale_);
}

std::optional<Eigen::Vector2d> BundleAdjustmentState::CalculateObservationError(
    std::size_t observation) const {
  const std::size_t camera = layout_.topology().observation_cameras()[observation];
  const Intrinsics& intrinsics = values_.intrinsics[layout_.topology().camera_shared()[camera]];
  const Eigen::Vector3d in_camera =
      values_.rotations[camera] *
          values_.points[layout_.topology().observation_points()[observation]] +
      values_.translations[camera];
  if (!(in_camera.z() > kMinDepth_)) {
    return std::nullopt;
  }
  const double u = in_camera.x() / in_camera.z();
  const double v = in_camera.y() / in_camera.z();
  const double squared_radius = u * u + v * v;
  const double distortion = 1.0 + intrinsics.radial * squared_radius +
                            intrinsics.second_radial * squared_radius * squared_radius;
  const double distorted_u = u * distortion + 2.0 * intrinsics.first_tangential * u * v +
                             intrinsics.second_tangential * (squared_radius + 2.0 * u * u);
  const double distorted_v = v * distortion +
                             intrinsics.first_tangential * (squared_radius + 2.0 * v * v) +
                             2.0 * intrinsics.second_tangential * u * v;
  return Eigen::Vector2d(
      intrinsics.focal_x * distorted_u + intrinsics.center_x - measurements_[observation].x(),
      intrinsics.focal_y * distorted_v + intrinsics.center_y - measurements_[observation].y());
}

void BundleAdjustmentState::KeepPrevious() {
  previous_ = values_;
  previous_errors_ = errors_;
  previous_cost_ = cost_;
}

bool BundleAdjustmentState::HasTangentialDistortion() const {
  return !values_.intrinsics.empty() &&
         values_.intrinsics.front().model == domain::frame::SparseCameraModel::kOpencv;
}

const SchurComplementTopology& BundleAdjustmentState::topology() const {
  return layout_.topology();
}

void BundleAdjustmentState::Upload(SchurComplementPassWithVulkan& pass) const {
  pass.UploadState(kCameraSlot_, CalculateCameraStates());
  pass.UploadState(kPointSlot_, FloatStateConverter::Run(values_.points));
  pass.UploadState(kSharedSlot_, CalculateIntrinsicsStates());
  pass.UploadState(kErrorSlot_, CalculateErrorStates());
}

std::vector<GpuBundleAdjustmentCamera> BundleAdjustmentState::CalculateCameraStates() const {
  std::vector<GpuBundleAdjustmentCamera> cameras(values_.rotations.size());
  for (std::size_t camera = 0; camera < values_.rotations.size(); ++camera) {
    const Eigen::Matrix3d rotation = values_.rotations[camera].toRotationMatrix();
    for (Eigen::Index row = 0; row < 3; ++row) {
      for (Eigen::Index column = 0; column < 3; ++column) {
        cameras[camera].rotation[row * 3 + column] = static_cast<float>(rotation(row, column));
      }
    }
    for (Eigen::Index axis = 0; axis < 3; ++axis) {
      cameras[camera].translation[axis] = static_cast<float>(values_.translations[camera](axis));
    }
  }
  return cameras;
}

std::vector<GpuBundleAdjustmentIntrinsics> BundleAdjustmentState::CalculateIntrinsicsStates()
    const {
  std::vector<GpuBundleAdjustmentIntrinsics> states(values_.intrinsics.size());
  for (std::size_t shared = 0; shared < values_.intrinsics.size(); ++shared) {
    const Intrinsics& intrinsics = values_.intrinsics[shared];
    GpuBundleAdjustmentIntrinsics& state = states[shared];
    state.focal_x = static_cast<float>(intrinsics.focal_x);
    state.focal_y = static_cast<float>(intrinsics.focal_y);
    state.center_x = static_cast<float>(intrinsics.center_x);
    state.center_y = static_cast<float>(intrinsics.center_y);
    state.radial = static_cast<float>(intrinsics.radial);
    state.model = static_cast<float>(static_cast<int>(intrinsics.model));
    state.second_radial = static_cast<float>(intrinsics.second_radial);
    state.first_tangential = static_cast<float>(intrinsics.first_tangential);
    state.second_tangential = static_cast<float>(intrinsics.second_tangential);
  }
  return states;
}

std::vector<float> BundleAdjustmentState::CalculateErrorStates() const {
  std::vector<float> errors;
  errors.reserve(SparseLeastSquaresKernels::kBundleAdjustmentResidualSize_ * errors_.size());
  for (const auto& error : errors_) {
    errors.push_back(static_cast<float>(error.x()));
    errors.push_back(static_cast<float>(error.y()));
  }
  return errors;
}

double BundleAdjustmentState::Cost() const {
  return cost_;
}

void BundleAdjustmentState::Move(const Eigen::VectorXd& reduced_step,
                                 const Eigen::Matrix<double, Eigen::Dynamic, 3>& point_steps,
                                 double) {
  KeepPrevious();
  const std::size_t camera_step_size = SparseLeastSquaresKernels::kBundleAdjustmentCameraSize_;
  const std::size_t camera_count = values_.rotations.size();
  for (std::size_t camera = 0; camera < camera_count; ++camera) {
    const Eigen::Index offset = static_cast<Eigen::Index>(camera * camera_step_size);
    const Eigen::Vector3d rotation_step = reduced_step.segment<3>(offset);
    const double angle = rotation_step.norm();
    const Eigen::Quaterniond turn =
        angle > 0.0 ? Eigen::Quaterniond(Eigen::AngleAxisd(angle, rotation_step / angle))
                    : Eigen::Quaterniond::Identity();
    values_.rotations[camera] = (turn * values_.rotations[camera]).normalized();
    values_.translations[camera] =
        turn * values_.translations[camera] + reduced_step.segment<3>(offset + 3);
  }
  for (std::size_t shared = 0; shared < values_.intrinsics.size(); ++shared) {
    const Eigen::Index offset =
        static_cast<Eigen::Index>(camera_count * camera_step_size + shared * SharedStepSize());
    MoveIntrinsics(reduced_step, offset, &values_.intrinsics[shared]);
  }
  for (std::size_t point = 0; point < values_.points.size(); ++point) {
    values_.points[point] += point_steps.row(static_cast<Eigen::Index>(point)).transpose();
  }
  UpdateErrorsAndCost();
}

std::size_t BundleAdjustmentState::SharedStepSize() const {
  return HasTangentialDistortion()
             ? SparseLeastSquaresKernels::kTangentialBundleAdjustmentSharedSize_
             : SparseLeastSquaresKernels::kBundleAdjustmentSharedSize_;
}

void BundleAdjustmentState::MoveIntrinsics(const Eigen::VectorXd& reduced_step, Eigen::Index offset,
                                           Intrinsics* intrinsics) {
  intrinsics->focal_x += reduced_step(offset);
  if (intrinsics->model == domain::frame::SparseCameraModel::kOpencv) {
    intrinsics->focal_y += reduced_step(offset + 1);
    intrinsics->radial += reduced_step(offset + 2);
    intrinsics->second_radial += reduced_step(offset + 3);
    intrinsics->first_tangential += reduced_step(offset + 4);
    intrinsics->second_tangential += reduced_step(offset + 5);
    return;
  }
  if (intrinsics->model == domain::frame::SparseCameraModel::kPinhole) {
    intrinsics->focal_y += reduced_step(offset + 1);
    return;
  }
  intrinsics->focal_y += reduced_step(offset);
  if (intrinsics->model == domain::frame::SparseCameraModel::kSimpleRadial) {
    intrinsics->radial += reduced_step(offset + 1);
  }
}

void BundleAdjustmentState::Revert() {
  values_ = previous_;
  errors_ = previous_errors_;
  cost_ = previous_cost_;
}

void BundleAdjustmentState::Write(domain::sfm::SfmReconstruction* reconstruction) const {
  for (std::size_t camera = 0; camera < values_.rotations.size(); ++camera) {
    const std::size_t image = layout_.image_of_camera()[camera];
    const Eigen::Matrix3d rotation = values_.rotations[camera].toRotationMatrix();
    reconstruction->rotations_camera_from_world()[image] = rotation;
    reconstruction->translations_camera_from_world().row(static_cast<Eigen::Index>(image)) =
        (scale_ * values_.translations[camera] - rotation * center_).transpose();
  }
  for (std::size_t point = 0; point < values_.points.size(); ++point) {
    reconstruction->point_positions().row(static_cast<Eigen::Index>(
        layout_.track_of_point()[point])) = (scale_ * values_.points[point] + center_).transpose();
  }
  for (std::size_t shared = 0; shared < values_.intrinsics.size(); ++shared) {
    WriteIntrinsics(values_.intrinsics[shared], &reconstruction->cameras()[shared]);
  }
}

void BundleAdjustmentState::WriteIntrinsics(const Intrinsics& intrinsics,
                                            domain::frame::SparseCamera* camera) {
  std::vector<double>& params = camera->params();
  const std::size_t focal_count = camera->FocalCount();
  const std::size_t first_coefficient =
      focal_count + domain::frame::SparseCamera::kPrincipalPointValueCount_;
  params[0] = intrinsics.focal_x;
  if (focal_count > 1) {
    params[1] = intrinsics.focal_y;
  }
  if (intrinsics.model == domain::frame::SparseCameraModel::kSimpleRadial) {
    params[first_coefficient] = intrinsics.radial;
  }
  if (intrinsics.model == domain::frame::SparseCameraModel::kOpencv) {
    params[first_coefficient] = intrinsics.radial;
    params[first_coefficient + 1] = intrinsics.second_radial;
    params[first_coefficient + 2] = intrinsics.first_tangential;
    params[first_coefficient + 3] = intrinsics.second_tangential;
  }
}

}  // namespace phase::infrastructure::sfm
