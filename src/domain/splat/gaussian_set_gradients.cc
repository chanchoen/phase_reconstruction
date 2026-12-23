#include "domain/splat/gaussian_set_gradients.h"
#include "domain/splat/gaussian_set.h"

namespace phase::domain::splat {

bool GaussianSetGradients::IsValid() const {
  const Eigen::Index count = positions_.rows();
  return positions_.cols() == 3 && log_scales_.rows() == count && log_scales_.cols() == 3 &&
         rotations_.rows() == count && rotations_.cols() == GaussianSet::kRotationColumnCount_ &&
         logit_opacities_.size() == count && sh_coefficients_.rows() == count &&
         (mean_pixels_.size() == 0 || (mean_pixels_.rows() == count && mean_pixels_.cols() == 2));
}

const Eigen::MatrixXf& GaussianSetGradients::positions() const {
  return positions_;
}

Eigen::MatrixXf& GaussianSetGradients::positions() {
  return positions_;
}

void GaussianSetGradients::set_positions(const Eigen::MatrixXf& positions) {
  positions_ = positions;
}

const Eigen::MatrixXf& GaussianSetGradients::log_scales() const {
  return log_scales_;
}

Eigen::MatrixXf& GaussianSetGradients::log_scales() {
  return log_scales_;
}

void GaussianSetGradients::set_log_scales(const Eigen::MatrixXf& log_scales) {
  log_scales_ = log_scales;
}

const Eigen::MatrixXf& GaussianSetGradients::rotations() const {
  return rotations_;
}

Eigen::MatrixXf& GaussianSetGradients::rotations() {
  return rotations_;
}

void GaussianSetGradients::set_rotations(const Eigen::MatrixXf& rotations) {
  rotations_ = rotations;
}

const Eigen::VectorXf& GaussianSetGradients::logit_opacities() const {
  return logit_opacities_;
}

Eigen::VectorXf& GaussianSetGradients::logit_opacities() {
  return logit_opacities_;
}

void GaussianSetGradients::set_logit_opacities(const Eigen::VectorXf& logit_opacities) {
  logit_opacities_ = logit_opacities;
}

const Eigen::MatrixXf& GaussianSetGradients::sh_coefficients() const {
  return sh_coefficients_;
}

Eigen::MatrixXf& GaussianSetGradients::sh_coefficients() {
  return sh_coefficients_;
}

void GaussianSetGradients::set_sh_coefficients(const Eigen::MatrixXf& sh_coefficients) {
  sh_coefficients_ = sh_coefficients;
}

const Eigen::MatrixXf& GaussianSetGradients::mean_pixels() const {
  return mean_pixels_;
}

Eigen::MatrixXf& GaussianSetGradients::mean_pixels() {
  return mean_pixels_;
}

void GaussianSetGradients::set_mean_pixels(const Eigen::MatrixXf& mean_pixels) {
  mean_pixels_ = mean_pixels;
}

const frame::CameraPoseVector& GaussianSetGradients::camera_pose() const {
  return camera_pose_;
}

frame::CameraPoseVector& GaussianSetGradients::camera_pose() {
  return camera_pose_;
}

void GaussianSetGradients::set_camera_pose(const frame::CameraPoseVector& camera_pose) {
  camera_pose_ = camera_pose;
}

}  // namespace phase::domain::splat
