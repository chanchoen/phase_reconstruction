#ifndef TEST_UNIT_TEST_SUPPORT_HOST_GAUSSIAN_PARAMETER_UPDATER_H_
#define TEST_UNIT_TEST_SUPPORT_HOST_GAUSSIAN_PARAMETER_UPDATER_H_

#include <stdexcept>
#include <string>
#include <vector>

#include "core/ports/reconstruction/gaussian_parameter_updater.h"
#include "domain/splat/adam_optimizer_state.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/gaussian_set_gradients.h"
#include "domain/splat/optimization_settings.h"
#include "test_support/cpu_reference/gaussian_parameter_updater_with_adam.h"

namespace phase::test_support {
class HostGaussianParameterUpdater final : public core::ports::GaussianParameterUpdater {
 public:
  std::string backend_name() const override { return "host"; }

  void Load(const domain::splat::GaussianSet& gaussians,
            const domain::splat::AdamOptimizerState& state) override {
    gaussians_ = gaussians;
    state_ = state;
  }

  void Step(const domain::splat::GaussianSetGradients& gradients,
            const domain::splat::OptimizationLearningRates& learning_rates) override {
    if (!core::geometry::GaussianParameterUpdaterWithAdam::Run(gradients, learning_rates, &state_,
                                                               &gaussians_)) {
      throw std::invalid_argument("The host test updater got gradients of another shape.");
    }
  }

  void LimitShDegree(int) override {}

  void ReadParameters(domain::splat::GaussianSet* gaussians) override { *gaussians = gaussians_; }

  void Read(domain::splat::GaussianSet* gaussians,
            domain::splat::AdamOptimizerState* state) override {
    *gaussians = gaussians_;
    *state = state_;
  }

  core::ports::StructureDensifyOutcome DensifyWithStructure(
      const core::ports::StructureDensifyRequest&) override {
    return Unchanged();
  }

  void ResetOpacity(float) override {}

  core::ports::StructureDensifyOutcome PruneByRemovalCost(float) override { return Unchanged(); }

  void UpdateSmoothingFilter(const std::vector<domain::frame::PinholeCamera>&) override {}

 private:
  core::ports::StructureDensifyOutcome Unchanged() const {
    core::ports::StructureDensifyOutcome outcome;
    outcome.set_gaussian_count(static_cast<int>(gaussians_.size()));
    return outcome;
  }

  domain::splat::GaussianSet gaussians_;
  domain::splat::AdamOptimizerState state_;
};

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_HOST_GAUSSIAN_PARAMETER_UPDATER_H_
