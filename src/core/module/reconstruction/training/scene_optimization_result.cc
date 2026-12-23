#include "core/module/reconstruction/training/scene_optimization_result.h"

namespace phase::core::module {

const domain::splat::GaussianSet& SceneOptimizationResult::gaussians() const {
  return gaussians_;
}

domain::splat::GaussianSet& SceneOptimizationResult::gaussians() {
  return gaussians_;
}

void SceneOptimizationResult::set_gaussians(const domain::splat::GaussianSet& gaussians) {
  gaussians_ = gaussians;
}

const std::vector<domain::splat::IterationReport>& SceneOptimizationResult::iteration_reports()
    const {
  return iteration_reports_;
}

std::vector<domain::splat::IterationReport>& SceneOptimizationResult::iteration_reports() {
  return iteration_reports_;
}

void SceneOptimizationResult::set_iteration_reports(
    const std::vector<domain::splat::IterationReport>& iteration_reports) {
  iteration_reports_ = iteration_reports;
}

const std::vector<domain::frame::PinholeCamera>& SceneOptimizationResult::cameras() const {
  return cameras_;
}

std::vector<domain::frame::PinholeCamera>& SceneOptimizationResult::cameras() {
  return cameras_;
}

void SceneOptimizationResult::set_cameras(
    const std::vector<domain::frame::PinholeCamera>& cameras) {
  cameras_ = cameras;
}

bool SceneOptimizationResult::was_cancelled() const {
  return was_cancelled_;
}

void SceneOptimizationResult::set_was_cancelled(bool was_cancelled) {
  was_cancelled_ = was_cancelled;
}

SceneOptimizationStop SceneOptimizationResult::stop() const {
  return stop_;
}

void SceneOptimizationResult::set_stop(SceneOptimizationStop stop) {
  stop_ = stop;
}

const std::string& SceneOptimizationResult::stop_message() const {
  return stop_message_;
}

void SceneOptimizationResult::set_stop_message(const std::string& stop_message) {
  stop_message_ = stop_message;
}

const geometry::OptimizationMemoryEstimate& SceneOptimizationResult::memory_estimate() const {
  return memory_estimate_;
}

geometry::OptimizationMemoryEstimate& SceneOptimizationResult::memory_estimate() {
  return memory_estimate_;
}

void SceneOptimizationResult::set_memory_estimate(
    const geometry::OptimizationMemoryEstimate& memory_estimate) {
  memory_estimate_ = memory_estimate;
}

std::size_t SceneOptimizationResult::memory_budget_bytes() const {
  return memory_budget_bytes_;
}

void SceneOptimizationResult::set_memory_budget_bytes(std::size_t memory_budget_bytes) {
  memory_budget_bytes_ = memory_budget_bytes;
}

bool SceneOptimizationResult::memory_budget_covers_host() const {
  return memory_budget_covers_host_;
}

void SceneOptimizationResult::set_memory_budget_covers_host(bool memory_budget_covers_host) {
  memory_budget_covers_host_ = memory_budget_covers_host;
}

std::size_t SceneOptimizationResult::suggested_max_gaussian_count() const {
  return suggested_max_gaussian_count_;
}

void SceneOptimizationResult::set_suggested_max_gaussian_count(
    std::size_t suggested_max_gaussian_count) {
  suggested_max_gaussian_count_ = suggested_max_gaussian_count;
}

const std::string& SceneOptimizationResult::memory_warning_code() const {
  return memory_warning_code_;
}

void SceneOptimizationResult::set_memory_warning_code(const std::string& memory_warning_code) {
  memory_warning_code_ = memory_warning_code;
}

std::size_t SceneOptimizationResult::memory_required_bytes() const {
  return memory_required_bytes_;
}

void SceneOptimizationResult::set_memory_required_bytes(std::size_t memory_required_bytes) {
  memory_required_bytes_ = memory_required_bytes;
}

int SceneOptimizationResult::effective_max_gaussian_count() const {
  return effective_max_gaussian_count_;
}

void SceneOptimizationResult::set_effective_max_gaussian_count(int effective_max_gaussian_count) {
  effective_max_gaussian_count_ = effective_max_gaussian_count;
}

int SceneOptimizationResult::dropped_non_finite_count() const {
  return dropped_non_finite_count_;
}

void SceneOptimizationResult::set_dropped_non_finite_count(int dropped_non_finite_count) {
  dropped_non_finite_count_ = dropped_non_finite_count;
}

float SceneOptimizationResult::effective_scene_scale() const {
  return effective_scene_scale_;
}

void SceneOptimizationResult::set_effective_scene_scale(float effective_scene_scale) {
  effective_scene_scale_ = effective_scene_scale;
}

const std::vector<std::string>& SceneOptimizationResult::warnings() const {
  return warnings_;
}

std::vector<std::string>& SceneOptimizationResult::warnings() {
  return warnings_;
}

void SceneOptimizationResult::set_warnings(const std::vector<std::string>& warnings) {
  warnings_ = warnings;
}

const std::optional<domain::splat::SceneOptimizationFailure>& SceneOptimizationResult::failure()
    const {
  return failure_;
}

void SceneOptimizationResult::set_failure(
    const std::optional<domain::splat::SceneOptimizationFailure>& failure) {
  failure_ = failure;
}

std::size_t SceneOptimizationResult::failure_view_index() const {
  return failure_view_index_;
}

void SceneOptimizationResult::set_failure_view_index(std::size_t failure_view_index) {
  failure_view_index_ = failure_view_index;
}

const std::optional<geometry::RasterizationInputFailure>& SceneOptimizationResult::render_failure()
    const {
  return render_failure_;
}

void SceneOptimizationResult::set_render_failure(
    const std::optional<geometry::RasterizationInputFailure>& render_failure) {
  render_failure_ = render_failure;
}

}  // namespace phase::core::module
