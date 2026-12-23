#include "domain/frame/camera_trajectory.h"

#include <cmath>
#include <cstddef>

namespace phase::domain::frame {

bool TrajectoryIntrinsics::IsValid() const {
  return std::isfinite(fx_) && std::isfinite(fy_) && std::isfinite(cx_) && std::isfinite(cy_) &&
         fx_ > 0.0 && fy_ > 0.0;
}

double TrajectoryIntrinsics::fx() const {
  return fx_;
}

void TrajectoryIntrinsics::set_fx(double fx) {
  fx_ = fx;
}

double TrajectoryIntrinsics::fy() const {
  return fy_;
}

void TrajectoryIntrinsics::set_fy(double fy) {
  fy_ = fy;
}

double TrajectoryIntrinsics::cx() const {
  return cx_;
}

void TrajectoryIntrinsics::set_cx(double cx) {
  cx_ = cx;
}

double TrajectoryIntrinsics::cy() const {
  return cy_;
}

void TrajectoryIntrinsics::set_cy(double cy) {
  cy_ = cy;
}

const std::string& TrajectorySample::name() const {
  return name_;
}

void TrajectorySample::set_name(const std::string& name) {
  name_ = name;
}

double TrajectorySample::time_s() const {
  return time_s_;
}

void TrajectorySample::set_time_s(double time_s) {
  time_s_ = time_s;
}

const geometry::RigidTransform& TrajectorySample::pose() const {
  return pose_;
}

geometry::RigidTransform& TrajectorySample::pose() {
  return pose_;
}

void TrajectorySample::set_pose(const geometry::RigidTransform& pose) {
  pose_ = pose;
}

const Eigen::Matrix4d& TrajectorySample::world_from_camera() const {
  return world_from_camera_;
}

Eigen::Matrix4d& TrajectorySample::world_from_camera() {
  return world_from_camera_;
}

void TrajectorySample::set_world_from_camera(const Eigen::Matrix4d& world_from_camera) {
  world_from_camera_ = world_from_camera;
}

const std::optional<TrajectoryIntrinsics>& TrajectorySample::intrinsics() const {
  return intrinsics_;
}

std::optional<TrajectoryIntrinsics>& TrajectorySample::intrinsics() {
  return intrinsics_;
}

void TrajectorySample::set_intrinsics(const std::optional<TrajectoryIntrinsics>& intrinsics) {
  intrinsics_ = intrinsics;
}

bool CameraTrajectory::IsValid() const {
  for (std::size_t index = 0; index < samples_.size(); ++index) {
    const TrajectorySample& sample = samples_[index];
    if (!std::isfinite(sample.time_s()) || !sample.pose().IsValid() ||
        !sample.world_from_camera().allFinite()) {
      return false;
    }
    if (sample.intrinsics().has_value() && !sample.intrinsics()->IsValid()) {
      return false;
    }
    if (index > 0 && !(samples_[index - 1].time_s() < sample.time_s())) {
      return false;
    }
  }
  return true;
}

const std::vector<TrajectorySample>& CameraTrajectory::samples() const {
  return samples_;
}

std::vector<TrajectorySample>& CameraTrajectory::samples() {
  return samples_;
}

void CameraTrajectory::set_samples(const std::vector<TrajectorySample>& samples) {
  samples_ = samples;
}

TrajectoryAxes CameraTrajectory::axes() const {
  return axes_;
}

void CameraTrajectory::set_axes(TrajectoryAxes axes) {
  axes_ = axes;
}

TrajectoryWorldUp CameraTrajectory::world_up() const {
  return world_up_;
}

void CameraTrajectory::set_world_up(TrajectoryWorldUp world_up) {
  world_up_ = world_up;
}

TrajectoryFormat CameraTrajectory::format() const {
  return format_;
}

void CameraTrajectory::set_format(TrajectoryFormat format) {
  format_ = format;
}

TrajectoryPoseSource CameraTrajectory::pose_source() const {
  return pose_source_;
}

void CameraTrajectory::set_pose_source(TrajectoryPoseSource pose_source) {
  pose_source_ = pose_source;
}

bool CameraTrajectory::is_scale_measured() const {
  return is_scale_measured_;
}

void CameraTrajectory::set_is_scale_measured(bool is_scale_measured) {
  is_scale_measured_ = is_scale_measured;
}

}  // namespace phase::domain::frame
