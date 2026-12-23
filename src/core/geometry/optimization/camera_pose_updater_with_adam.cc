#include "core/geometry/optimization/camera_pose_updater_with_adam.h"

#include <cmath>

namespace phase::core::geometry {

const domain::frame::CameraPoseVector& CameraPoseAdamState::first_moment() const {
  return first_moment_;
}

domain::frame::CameraPoseVector& CameraPoseAdamState::first_moment() {
  return first_moment_;
}

void CameraPoseAdamState::set_first_moment(const domain::frame::CameraPoseVector& first_moment) {
  first_moment_ = first_moment;
}

const domain::frame::CameraPoseVector& CameraPoseAdamState::second_moment() const {
  return second_moment_;
}

domain::frame::CameraPoseVector& CameraPoseAdamState::second_moment() {
  return second_moment_;
}

void CameraPoseAdamState::set_second_moment(const domain::frame::CameraPoseVector& second_moment) {
  second_moment_ = second_moment;
}

int CameraPoseAdamState::step_count() const {
  return step_count_;
}

void CameraPoseAdamState::set_step_count(int step_count) {
  step_count_ = step_count;
}

bool CameraPoseUpdaterWithAdam::Run(const domain::frame::CameraPoseVector& pose_gradient,
                                    float learning_rate, CameraPoseAdamState* state,
                                    domain::frame::PinholeCamera* camera) {
  if (state == nullptr || camera == nullptr) {
    return false;
  }
  if (!pose_gradient.allFinite() || !(learning_rate >= 0.0f)) {
    return false;
  }

  constexpr float kBeta1 = domain::splat::AdamHyperparameters::kBeta1_;
  constexpr float kBeta2 = domain::splat::AdamHyperparameters::kBeta2_;
  state->set_step_count(state->step_count() + 1);
  const double step = static_cast<double>(state->step_count());
  const float first_bias_correction =
      static_cast<float>(1.0 - std::pow(static_cast<double>(kBeta1), step));
  const float second_bias_correction =
      static_cast<float>(1.0 - std::pow(static_cast<double>(kBeta2), step));
  domain::frame::CameraPoseVector& first_moment = state->first_moment();
  domain::frame::CameraPoseVector& second_moment = state->second_moment();
  first_moment = kBeta1 * first_moment + (1.0f - kBeta1) * pose_gradient;
  second_moment =
      kBeta2 * second_moment + (1.0f - kBeta2) * pose_gradient.cwiseProduct(pose_gradient);
  const domain::frame::CameraPoseVector corrected_first = first_moment / first_bias_correction;
  const domain::frame::CameraPoseVector corrected_second = second_moment / second_bias_correction;
  const domain::frame::CameraPoseVector delta =
      -learning_rate * corrected_first.cwiseQuotient((corrected_second.cwiseSqrt().array() +
                                                      domain::splat::AdamHyperparameters::kEpsilon_)
                                                         .matrix());

  const Eigen::Vector3d rotation_delta = delta.tail<3>().cast<double>();
  const double angle = rotation_delta.norm();
  Eigen::Matrix3d rotation_increment = Eigen::Matrix3d::Identity();
  if (angle > 0.0) {
    rotation_increment = Eigen::AngleAxisd(angle, rotation_delta / angle).toRotationMatrix();
  }
  const Eigen::Matrix3d rotation =
      rotation_increment * camera->rotation_camera_from_world().cast<double>();
  const Eigen::Vector3d translation =
      rotation_increment * camera->translation_camera_from_world().cast<double>() +
      delta.head<3>().cast<double>();
  camera->rotation_camera_from_world() =
      Eigen::Quaterniond(rotation).normalized().toRotationMatrix().cast<float>();
  camera->translation_camera_from_world() = translation.cast<float>();
  return true;
}

}  // namespace phase::core::geometry
