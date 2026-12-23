#include "core/module/reconstruction/training/scene_optimization_stage_failure.h"

namespace phase::core::module {

const std::optional<domain::splat::SceneOptimizationFailure>&
SceneOptimizationStageFailure::failure() const {
  return failure_;
}

void SceneOptimizationStageFailure::set_failure(
    const std::optional<domain::splat::SceneOptimizationFailure>& failure) {
  failure_ = failure;
}

std::size_t SceneOptimizationStageFailure::view_index() const {
  return view_index_;
}

void SceneOptimizationStageFailure::set_view_index(std::size_t view_index) {
  view_index_ = view_index;
}

const std::optional<geometry::RasterizationInputFailure>&
SceneOptimizationStageFailure::render_failure() const {
  return render_failure_;
}

void SceneOptimizationStageFailure::set_render_failure(
    const std::optional<geometry::RasterizationInputFailure>& render_failure) {
  render_failure_ = render_failure;
}

}  // namespace phase::core::module
