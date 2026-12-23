#ifndef TEST_UNIT_CORE_MODULE_RECONSTRUCTION_TRAINING_PARAMETER_STEP_TEST_SUPPORT_H_
#define TEST_UNIT_CORE_MODULE_RECONSTRUCTION_TRAINING_PARAMETER_STEP_TEST_SUPPORT_H_

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "core/module/reconstruction/training/gaussian_parameter_step_state.h"
#include "core/module/reconstruction/training/gaussian_training_parameters.h"
#include "core/ports/reconstruction/gaussian_parameter_updater.h"
#include "core/ports/reconstruction/splat_training_rasterizer.h"
#include "domain/splat/adam_optimizer_state.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/gaussian_set_gradients.h"
#include "domain/splat/optimization_settings.h"
#include "scene_optimization_test_support.h"
#include "test_support/host_training_rasterizer.h"

namespace phase::core::module::test_support {

struct UpdaterCalls {
  int load_count = 0;
  int read_parameters_count = 0;
  int read_count = 0;
  int step_count = 0;
};

class RecordingParameterUpdater final : public ports::GaussianParameterUpdater {
 public:
  explicit RecordingParameterUpdater(UpdaterCalls* calls) : calls_(calls) {}

  std::string backend_name() const override { return "recording"; }
  void Load(const domain::splat::GaussianSet&, const domain::splat::AdamOptimizerState&) override {
    ++calls_->load_count;
  }
  void Step(const domain::splat::GaussianSetGradients&,
            const domain::splat::OptimizationLearningRates&) override {
    ++calls_->step_count;
  }
  void LimitShDegree(int) override {}
  void ReadParameters(domain::splat::GaussianSet*) override { ++calls_->read_parameters_count; }
  void Read(domain::splat::GaussianSet*, domain::splat::AdamOptimizerState*) override {
    ++calls_->read_count;
  }
  ports::StructureDensifyOutcome DensifyWithStructure(
      const ports::StructureDensifyRequest&) override {
    return {};
  }
  void ResetOpacity(float) override {}
  ports::StructureDensifyOutcome PruneByRemovalCost(float) override { return {}; }
  void UpdateSmoothingFilter(const std::vector<domain::frame::PinholeCamera>&) override {}

 private:
  UpdaterCalls* calls_;
};

class DeviceUpdatingRasterizer final : public phase::test_support::HostTrainingRasterizer {
 public:
  explicit DeviceUpdatingRasterizer(UpdaterCalls* calls) : calls_(calls) {}

  std::string backend_name() const override { return "device_updating"; }
  std::unique_ptr<ports::GaussianParameterUpdater> CreateGaussianParameterUpdater() override {
    return std::make_unique<RecordingParameterUpdater>(calls_);
  }
  bool BindResidentParameters(ports::GaussianParameterUpdater* updater) override {
    return updater != nullptr;
  }

 private:
  UpdaterCalls* calls_;
};

inline GaussianParameterStepState MakeDeviceStepState(UpdaterCalls* calls) {
  GaussianParameterStepState state;
  state.set_device_updater(std::make_unique<RecordingParameterUpdater>(calls));
  return state;
}

inline GaussianTrainingParameters MakeStepParameters() {
  const SceneOptimizationTestScene scene = MakeSceneOptimizationTestScene(1);
  GaussianTrainingParameters parameters;
  parameters.gaussians() = scene.guess;
  parameters.cameras().push_back(scene.views[0].camera());
  parameters.pose_states().resize(1);
  return parameters;
}

}  // namespace phase::core::module::test_support

#endif  // TEST_UNIT_CORE_MODULE_RECONSTRUCTION_TRAINING_PARAMETER_STEP_TEST_SUPPORT_H_
