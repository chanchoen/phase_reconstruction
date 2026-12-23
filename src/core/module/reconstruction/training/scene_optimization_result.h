#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_SCENE_OPTIMIZATION_RESULT_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_SCENE_OPTIMIZATION_RESULT_H_

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "core/geometry/optimization/optimization_memory_estimate_calculator.h"
#include "core/geometry/splatting/rasterization_input_validator.h"
#include "core/module/reconstruction/training/scene_optimization_stage_failure.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/iteration_report.h"

namespace phase::core::module {

enum class SceneOptimizationStop { kCompleted, kCancelled, kResourceExhausted, kAborted };

class SceneOptimizationResult {
 public:
  const domain::splat::GaussianSet& gaussians() const;
  domain::splat::GaussianSet& gaussians();
  void set_gaussians(const domain::splat::GaussianSet& gaussians);
  const std::vector<domain::splat::IterationReport>& iteration_reports() const;
  std::vector<domain::splat::IterationReport>& iteration_reports();
  void set_iteration_reports(const std::vector<domain::splat::IterationReport>& iteration_reports);
  const std::vector<domain::frame::PinholeCamera>& cameras() const;
  std::vector<domain::frame::PinholeCamera>& cameras();
  void set_cameras(const std::vector<domain::frame::PinholeCamera>& cameras);
  bool was_cancelled() const;
  void set_was_cancelled(bool was_cancelled);
  SceneOptimizationStop stop() const;
  void set_stop(SceneOptimizationStop stop);
  const std::string& stop_message() const;
  void set_stop_message(const std::string& stop_message);
  const geometry::OptimizationMemoryEstimate& memory_estimate() const;
  geometry::OptimizationMemoryEstimate& memory_estimate();
  void set_memory_estimate(const geometry::OptimizationMemoryEstimate& memory_estimate);
  std::size_t memory_budget_bytes() const;
  void set_memory_budget_bytes(std::size_t memory_budget_bytes);
  bool memory_budget_covers_host() const;
  void set_memory_budget_covers_host(bool memory_budget_covers_host);
  std::size_t suggested_max_gaussian_count() const;
  void set_suggested_max_gaussian_count(std::size_t suggested_max_gaussian_count);
  const std::string& memory_warning_code() const;
  void set_memory_warning_code(const std::string& memory_warning_code);
  std::size_t memory_required_bytes() const;
  void set_memory_required_bytes(std::size_t memory_required_bytes);
  int effective_max_gaussian_count() const;
  void set_effective_max_gaussian_count(int effective_max_gaussian_count);
  int dropped_non_finite_count() const;
  void set_dropped_non_finite_count(int dropped_non_finite_count);
  float effective_scene_scale() const;
  void set_effective_scene_scale(float effective_scene_scale);
  const std::vector<std::string>& warnings() const;
  std::vector<std::string>& warnings();
  void set_warnings(const std::vector<std::string>& warnings);
  const std::optional<domain::splat::SceneOptimizationFailure>& failure() const;
  void set_failure(const std::optional<domain::splat::SceneOptimizationFailure>& failure);
  std::size_t failure_view_index() const;
  void set_failure_view_index(std::size_t failure_view_index);
  const std::optional<geometry::RasterizationInputFailure>& render_failure() const;
  void set_render_failure(const std::optional<geometry::RasterizationInputFailure>& render_failure);

 private:
  domain::splat::GaussianSet gaussians_;
  std::vector<domain::splat::IterationReport> iteration_reports_;
  std::vector<domain::frame::PinholeCamera> cameras_;
  bool was_cancelled_ = false;
  SceneOptimizationStop stop_ = SceneOptimizationStop::kCompleted;
  std::string stop_message_;
  geometry::OptimizationMemoryEstimate memory_estimate_;
  std::size_t memory_budget_bytes_ = 0;
  bool memory_budget_covers_host_ = false;
  std::size_t suggested_max_gaussian_count_ = 0;
  std::string memory_warning_code_;
  std::size_t memory_required_bytes_ = 0;
  int effective_max_gaussian_count_ = 0;
  int dropped_non_finite_count_ = 0;
  float effective_scene_scale_ = 0.0f;
  std::vector<std::string> warnings_;
  std::optional<domain::splat::SceneOptimizationFailure> failure_;
  std::size_t failure_view_index_ = 0;
  std::optional<geometry::RasterizationInputFailure> render_failure_;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_SCENE_OPTIMIZATION_RESULT_H_
