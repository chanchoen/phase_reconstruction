#include "core/module/reconstruction/training/iteration_outcome.h"

#include <gtest/gtest.h>

#include <optional>

namespace phase::core::module {

TEST(IterationOutcomeTest, StartsCompletedWithoutAReport) {
  const IterationOutcome outcome;
  EXPECT_FALSE(outcome.report().has_value());
  EXPECT_EQ(outcome.stop(), SceneOptimizationStop::kCompleted);
  EXPECT_TRUE(outcome.stop_message().empty());
  EXPECT_EQ(outcome.kept_iteration_count(), 0);
}

TEST(IterationOutcomeTest, KeepsTheFieldsItIsGiven) {
  domain::splat::IterationReport report;
  report.set_iteration(7);
  IterationOutcome outcome;
  outcome.set_report(report);
  outcome.set_stop(SceneOptimizationStop::kResourceExhausted);
  outcome.set_stop_message("out of memory");
  outcome.set_kept_iteration_count(6);
  ASSERT_TRUE(outcome.report().has_value());
  EXPECT_EQ(outcome.report()->iteration(), 7);
  EXPECT_EQ(outcome.stop(), SceneOptimizationStop::kResourceExhausted);
  EXPECT_EQ(outcome.stop_message(), "out of memory");
  EXPECT_EQ(outcome.kept_iteration_count(), 6);
}

TEST(IterationOutcomeTest, EditsTheReportInPlace) {
  IterationOutcome outcome;
  outcome.report().emplace();
  outcome.report()->set_view_index(2);
  ASSERT_TRUE(outcome.report().has_value());
  EXPECT_EQ(outcome.report()->view_index(), 2);
}

}  // namespace phase::core::module
