#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_GAUSSIAN_PARAMETER_STEP_STATE_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_GAUSSIAN_PARAMETER_STEP_STATE_H_

#include <memory>

#include "core/module/reconstruction/training/scene_optimization_stage_failure.h"
#include "core/ports/reconstruction/gaussian_parameter_updater.h"

namespace phase::core::module {

class GaussianParameterStepState {
 public:
  const std::unique_ptr<ports::GaussianParameterUpdater>& device_updater() const;
  void set_device_updater(std::unique_ptr<ports::GaussianParameterUpdater> device_updater);
  bool is_device_loaded() const;
  void set_is_device_loaded(bool is_device_loaded);
  bool is_mirror_stale() const;
  void set_is_mirror_stale(bool is_mirror_stale);
  const SceneOptimizationStageFailure& failure() const;
  SceneOptimizationStageFailure& failure();
  void set_failure(const SceneOptimizationStageFailure& failure);

 private:
  std::unique_ptr<ports::GaussianParameterUpdater> device_updater_;
  bool is_device_loaded_ = false;
  bool is_mirror_stale_ = false;
  SceneOptimizationStageFailure failure_;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_GAUSSIAN_PARAMETER_STEP_STATE_H_
