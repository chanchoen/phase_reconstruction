#include "domain/splat/optimization_settings.h"

namespace phase::domain::splat {

float OptimizationLearningRates::position() const {
  return position_;
}

void OptimizationLearningRates::set_position(float position) {
  position_ = position;
}

float OptimizationLearningRates::log_scale() const {
  return log_scale_;
}

void OptimizationLearningRates::set_log_scale(float log_scale) {
  log_scale_ = log_scale;
}

float OptimizationLearningRates::rotation() const {
  return rotation_;
}

void OptimizationLearningRates::set_rotation(float rotation) {
  rotation_ = rotation;
}

float OptimizationLearningRates::logit_opacity() const {
  return logit_opacity_;
}

void OptimizationLearningRates::set_logit_opacity(float logit_opacity) {
  logit_opacity_ = logit_opacity;
}

float OptimizationLearningRates::sh_dc() const {
  return sh_dc_;
}

void OptimizationLearningRates::set_sh_dc(float sh_dc) {
  sh_dc_ = sh_dc;
}

float OptimizationLearningRates::sh_rest() const {
  return sh_rest_;
}

void OptimizationLearningRates::set_sh_rest(float sh_rest) {
  sh_rest_ = sh_rest;
}

int OptimizationSettings::max_iterations() const {
  return max_iterations_;
}

void OptimizationSettings::set_max_iterations(int max_iterations) {
  max_iterations_ = max_iterations;
}

int OptimizationSettings::max_gaussian_count() const {
  return max_gaussian_count_;
}

void OptimizationSettings::set_max_gaussian_count(int max_gaussian_count) {
  max_gaussian_count_ = max_gaussian_count;
}

int OptimizationSettings::max_sh_degree() const {
  return max_sh_degree_;
}

void OptimizationSettings::set_max_sh_degree(int max_sh_degree) {
  max_sh_degree_ = max_sh_degree;
}

std::uint32_t OptimizationSettings::random_seed() const {
  return random_seed_;
}

void OptimizationSettings::set_random_seed(std::uint32_t random_seed) {
  random_seed_ = random_seed;
}

bool OptimizationSettings::enable_pose_refinement() const {
  return enable_pose_refinement_;
}

void OptimizationSettings::set_enable_pose_refinement(bool enable_pose_refinement) {
  enable_pose_refinement_ = enable_pose_refinement;
}

float OptimizationSettings::pose_learning_rate() const {
  return pose_learning_rate_;
}

void OptimizationSettings::set_pose_learning_rate(float pose_learning_rate) {
  pose_learning_rate_ = pose_learning_rate;
}

std::size_t OptimizationSettings::memory_budget_bytes() const {
  return memory_budget_bytes_;
}

void OptimizationSettings::set_memory_budget_bytes(std::size_t memory_budget_bytes) {
  memory_budget_bytes_ = memory_budget_bytes;
}

double OptimizationSettings::preview_interval_seconds() const {
  return preview_interval_seconds_;
}

void OptimizationSettings::set_preview_interval_seconds(double preview_interval_seconds) {
  preview_interval_seconds_ = preview_interval_seconds;
}

}  // namespace phase::domain::splat
