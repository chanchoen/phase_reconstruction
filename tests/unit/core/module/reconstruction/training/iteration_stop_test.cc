#include "core/module/reconstruction/training/iteration_stop.h"

#include <gtest/gtest.h>

namespace phase::core::module {

TEST(IterationStopTest, StartsAsAResourceStopAtTheFirstIteration) {
  const IterationStop iteration_stop;
  EXPECT_EQ(iteration_stop.stop(), SceneOptimizationStop::kResourceExhausted);
  EXPECT_TRUE(iteration_stop.message().empty());
  EXPECT_TRUE(iteration_stop.unrecovered_message().empty());
  EXPECT_EQ(iteration_stop.iteration(), 0);
}

TEST(IterationStopTest, KeepsTheFieldsItIsGiven) {
  IterationStop iteration_stop;
  iteration_stop.set_stop(SceneOptimizationStop::kAborted);
  iteration_stop.set_message("stopped");
  iteration_stop.set_unrecovered_message("not recovered");
  iteration_stop.set_iteration(12);
  EXPECT_EQ(iteration_stop.stop(), SceneOptimizationStop::kAborted);
  EXPECT_EQ(iteration_stop.message(), "stopped");
  EXPECT_EQ(iteration_stop.unrecovered_message(), "not recovered");
  EXPECT_EQ(iteration_stop.iteration(), 12);
}

}  // namespace phase::core::module
