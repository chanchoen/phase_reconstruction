#include "domain/splat/adam_optimizer_state.h"

namespace phase::domain::splat {

bool GaussianParameterMoments::IsValid() const {
  const Eigen::Index count = positions_.rows();
  return log_scales_.rows() == count && rotations_.rows() == count &&
         logit_opacities_.size() == count && sh_coefficients_.rows() == count;
}

const Eigen::MatrixXf& GaussianParameterMoments::positions() const {
  return positions_;
}

Eigen::MatrixXf& GaussianParameterMoments::positions() {
  return positions_;
}

void GaussianParameterMoments::set_positions(const Eigen::MatrixXf& positions) {
  positions_ = positions;
}

const Eigen::MatrixXf& GaussianParameterMoments::log_scales() const {
  return log_scales_;
}

Eigen::MatrixXf& GaussianParameterMoments::log_scales() {
  return log_scales_;
}

void GaussianParameterMoments::set_log_scales(const Eigen::MatrixXf& log_scales) {
  log_scales_ = log_scales;
}

const Eigen::MatrixXf& GaussianParameterMoments::rotations() const {
  return rotations_;
}

Eigen::MatrixXf& GaussianParameterMoments::rotations() {
  return rotations_;
}

void GaussianParameterMoments::set_rotations(const Eigen::MatrixXf& rotations) {
  rotations_ = rotations;
}

const Eigen::VectorXf& GaussianParameterMoments::logit_opacities() const {
  return logit_opacities_;
}

Eigen::VectorXf& GaussianParameterMoments::logit_opacities() {
  return logit_opacities_;
}

void GaussianParameterMoments::set_logit_opacities(const Eigen::VectorXf& logit_opacities) {
  logit_opacities_ = logit_opacities;
}

const Eigen::MatrixXf& GaussianParameterMoments::sh_coefficients() const {
  return sh_coefficients_;
}

Eigen::MatrixXf& GaussianParameterMoments::sh_coefficients() {
  return sh_coefficients_;
}

void GaussianParameterMoments::set_sh_coefficients(const Eigen::MatrixXf& sh_coefficients) {
  sh_coefficients_ = sh_coefficients;
}

bool AdamOptimizerState::IsStarted() const {
  return first_moments_.positions().rows() > 0;
}

bool AdamOptimizerState::IsValid() const {
  return step_count_ >= 0 && first_moments_.IsValid() && second_moments_.IsValid() &&
         first_moments_.positions().rows() == second_moments_.positions().rows();
}

const GaussianParameterMoments& AdamOptimizerState::first_moments() const {
  return first_moments_;
}

GaussianParameterMoments& AdamOptimizerState::first_moments() {
  return first_moments_;
}

void AdamOptimizerState::set_first_moments(const GaussianParameterMoments& first_moments) {
  first_moments_ = first_moments;
}

const GaussianParameterMoments& AdamOptimizerState::second_moments() const {
  return second_moments_;
}

GaussianParameterMoments& AdamOptimizerState::second_moments() {
  return second_moments_;
}

void AdamOptimizerState::set_second_moments(const GaussianParameterMoments& second_moments) {
  second_moments_ = second_moments;
}

int AdamOptimizerState::step_count() const {
  return step_count_;
}

void AdamOptimizerState::set_step_count(int step_count) {
  step_count_ = step_count;
}

}  // namespace phase::domain::splat
