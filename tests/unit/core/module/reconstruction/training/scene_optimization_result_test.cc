#include "core/module/reconstruction/training/scene_optimization_result.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "test_support/rasterization_test_support.h"

namespace phase::core::module {

TEST(SceneOptimizationResultTest, StartsCompletedAndEmpty) {
  const SceneOptimizationResult result;
  EXPECT_EQ(result.gaussians().size(), 0);
  EXPECT_TRUE(result.iteration_reports().empty());
  EXPECT_TRUE(result.cameras().empty());
  EXPECT_FALSE(result.was_cancelled());
  EXPECT_EQ(result.stop(), SceneOptimizationStop::kCompleted);
  EXPECT_TRUE(result.stop_message().empty());
  EXPECT_EQ(result.memory_estimate().gaussian_count(), 0u);
  EXPECT_EQ(result.memory_budget_bytes(), 0u);
  EXPECT_FALSE(result.memory_budget_covers_host());
  EXPECT_EQ(result.suggested_max_gaussian_count(), 0u);
  EXPECT_TRUE(result.memory_warning_code().empty());
  EXPECT_EQ(result.memory_required_bytes(), 0u);
  EXPECT_EQ(result.effective_max_gaussian_count(), 0);
  EXPECT_EQ(result.dropped_non_finite_count(), 0);
  EXPECT_EQ(result.effective_scene_scale(), 0.0f);
  EXPECT_TRUE(result.warnings().empty());
  EXPECT_FALSE(result.failure().has_value());
  EXPECT_EQ(result.failure_view_index(), 0u);
  EXPECT_FALSE(result.render_failure().has_value());
}

TEST(SceneOptimizationResultTest, KeepsTheFieldsItIsGiven) {
  domain::splat::GaussianSet gaussians = geometry::test_support::MakeEmptySet(0);
  geometry::test_support::AppendGaussian(&gaussians, Eigen::Vector3f::Zero(), 0.1f, 0.5f,
                                         Eigen::Vector3f::Constant(0.5f));
  domain::splat::IterationReport report;
  report.set_iteration(3);
  const std::vector<domain::frame::PinholeCamera> cameras = {
      geometry::test_support::MakeCamera(8, 6, 10.0f)};
  geometry::OptimizationMemoryEstimate memory_estimate;
  memory_estimate.set_gaussian_count(9);
  const std::vector<std::string> warnings = {"capped"};
  SceneOptimizationResult result;
  result.set_gaussians(gaussians);
  result.set_iteration_reports({report});
  result.set_cameras(cameras);
  result.set_was_cancelled(true);
  result.set_stop(SceneOptimizationStop::kCancelled);
  result.set_stop_message("cancelled");
  result.set_memory_estimate(memory_estimate);
  result.set_memory_budget_bytes(100);
  result.set_memory_budget_covers_host(true);
  result.set_suggested_max_gaussian_count(5);
  result.set_memory_warning_code("cap");
  result.set_memory_required_bytes(200);
  result.set_effective_max_gaussian_count(6);
  result.set_dropped_non_finite_count(1);
  result.set_effective_scene_scale(2.5f);
  result.set_warnings(warnings);
  result.set_failure(domain::splat::SceneOptimizationFailure::kNoViews);
  result.set_failure_view_index(4);
  result.set_render_failure(geometry::RasterizationInputFailure::kSettingsOutOfRange);
  EXPECT_EQ(result.gaussians().positions(), gaussians.positions());
  ASSERT_EQ(result.iteration_reports().size(), 1u);
  EXPECT_EQ(result.iteration_reports()[0].iteration(), 3);
  EXPECT_EQ(result.cameras(), cameras);
  EXPECT_TRUE(result.was_cancelled());
  EXPECT_EQ(result.stop(), SceneOptimizationStop::kCancelled);
  EXPECT_EQ(result.stop_message(), "cancelled");
  EXPECT_EQ(result.memory_estimate().gaussian_count(), 9u);
  EXPECT_EQ(result.memory_budget_bytes(), 100u);
  EXPECT_TRUE(result.memory_budget_covers_host());
  EXPECT_EQ(result.suggested_max_gaussian_count(), 5u);
  EXPECT_EQ(result.memory_warning_code(), "cap");
  EXPECT_EQ(result.memory_required_bytes(), 200u);
  EXPECT_EQ(result.effective_max_gaussian_count(), 6);
  EXPECT_EQ(result.dropped_non_finite_count(), 1);
  EXPECT_EQ(result.effective_scene_scale(), 2.5f);
  EXPECT_EQ(result.warnings(), warnings);
  EXPECT_EQ(result.failure(), domain::splat::SceneOptimizationFailure::kNoViews);
  EXPECT_EQ(result.failure_view_index(), 4u);
  EXPECT_EQ(result.render_failure(), geometry::RasterizationInputFailure::kSettingsOutOfRange);
}

TEST(SceneOptimizationResultTest, EditsItsValuesInPlace) {
  SceneOptimizationResult result;
  result.iteration_reports().emplace_back();
  result.cameras().push_back(geometry::test_support::MakeCamera(8, 6, 10.0f));
  result.warnings().push_back("warning");
  result.memory_estimate().set_view_bytes(7);
  result.gaussians().set_sh_degree(1);
  EXPECT_EQ(result.iteration_reports().size(), 1u);
  EXPECT_EQ(result.cameras().size(), 1u);
  EXPECT_EQ(result.warnings().size(), 1u);
  EXPECT_EQ(result.memory_estimate().view_bytes(), 7u);
  EXPECT_EQ(result.gaussians().sh_degree(), 1);
}

}  // namespace phase::core::module
