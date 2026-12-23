#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_SCENE_OPTIMIZATION_STAGE_FAILURE_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_SCENE_OPTIMIZATION_STAGE_FAILURE_H_

#include <cstddef>
#include <optional>

#include "core/geometry/splatting/rasterization_input_validator.h"
#include "domain/splat/scene_optimization_failure.h"

namespace phase::core::module {

class SceneOptimizationStageFailure {
 public:
  const std::optional<domain::splat::SceneOptimizationFailure>& failure() const;
  void set_failure(const std::optional<domain::splat::SceneOptimizationFailure>& failure);
  std::size_t view_index() const;
  void set_view_index(std::size_t view_index);
  const std::optional<geometry::RasterizationInputFailure>& render_failure() const;
  void set_render_failure(const std::optional<geometry::RasterizationInputFailure>& render_failure);

 private:
  std::optional<domain::splat::SceneOptimizationFailure> failure_;
  std::size_t view_index_ = 0;
  std::optional<geometry::RasterizationInputFailure> render_failure_;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_SCENE_OPTIMIZATION_STAGE_FAILURE_H_
