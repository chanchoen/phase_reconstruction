#include "core/module/reconstruction/training/optimization_iteration_recoverer.h"

#include <gtest/gtest.h>

#include "core/module/reconstruction/training/gaussian_parameter_step_state.h"
#include "core/module/reconstruction/training/gaussian_training_parameters.h"
#include "core/module/reconstruction/training/iteration_outcome.h"
#include "core/module/reconstruction/training/iteration_stop.h"
#include "core/module/reconstruction/training/scene_optimization_result.h"
#include "training_parameters_test_support.h"

namespace phase::core::module {

struct RecoveringIteration {
  static constexpr int kStoppedIteration_ = 7;
  static constexpr int kCurrentGaussianCount_ = 5;
  static constexpr const char* kMessage_ = "out of memory";
  static constexpr const char* kUnrecoveredMessage_ = "device lost";
};

static IterationStop MakeIterationStop() {
  IterationStop iteration_stop;
  iteration_stop.set_stop(SceneOptimizationStop::kResourceExhausted);
  iteration_stop.set_message(RecoveringIteration::kMessage_);
  iteration_stop.set_unrecovered_message(RecoveringIteration::kUnrecoveredMessage_);
  iteration_stop.set_iteration(RecoveringIteration::kStoppedIteration_);
  return iteration_stop;
}

TEST(OptimizationIterationRecovererTest, TheStoppedRunKeepsEveryCompletedIteration) {
  GaussianParameterStepState step_state;
  GaussianTrainingParameters parameters =
      test_support::MakeTrainingParameters(RecoveringIteration::kCurrentGaussianCount_);
  const IterationOutcome outcome =
      OptimizationIterationRecoverer::Run(MakeIterationStop(), &step_state, &parameters);
  EXPECT_FALSE(outcome.report().has_value());
  EXPECT_EQ(outcome.stop(), SceneOptimizationStop::kResourceExhausted);
  EXPECT_EQ(outcome.stop_message(), RecoveringIteration::kMessage_);
  EXPECT_EQ(outcome.kept_iteration_count(), RecoveringIteration::kStoppedIteration_);
  EXPECT_EQ(parameters.gaussians().size(), RecoveringIteration::kCurrentGaussianCount_);
}

}  // namespace phase::core::module
