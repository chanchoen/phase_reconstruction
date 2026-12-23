#include "core/module/reconstruction/training/max_long_side_advisor.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

#include "core/geometry/image/long_side_limit_size_calculator.h"
#include "core/geometry/optimization/max_long_side_suggestion_calculator.h"
#include "domain/frame/stored_image_size_policy.h"
#include "test_support/cpu_reference_rasterizer_test_support.h"
#include "test_support/host_training_rasterizer.h"

namespace phase::core::module {

using phase::test_support::SplatRasterizerWithCpuReference;

class BudgetedRasterizer final : public phase::test_support::HostTrainingRasterizer {
 public:
  explicit BudgetedRasterizer(domain::splat::SplatRasterizerMemoryBudget budget)
      : budget_(budget) {}

  std::string backend_name() const override { return "budgeted"; }
  domain::splat::SplatRasterizerMemoryBudget memory_budget() const override { return budget_; }

 private:
  domain::splat::SplatRasterizerMemoryBudget budget_;
};

static domain::splat::SplatRasterizerMemoryBudget MakeBudget(std::size_t bytes,
                                                             bool covers_host_memory) {
  domain::splat::SplatRasterizerMemoryBudget budget;
  budget.set_bytes(bytes);
  budget.set_covers_host_memory(covers_host_memory);
  return budget;
}

static domain::frame::SparseModel MakeModel(int image_count, int width, int height) {
  domain::frame::SparseModel model;
  domain::frame::SparseCamera camera;
  camera.set_camera_id(1);
  camera.set_width(static_cast<std::uint64_t>(width));
  camera.set_height(static_cast<std::uint64_t>(height));
  camera.set_params({100.0, 100.0, width / 2.0, height / 2.0});
  model.cameras().emplace(1, camera);
  for (int index = 0; index < image_count; ++index) {
    domain::frame::SparseImage image;
    image.set_image_id(static_cast<std::uint32_t>(index + 1));
    image.set_camera_id(1);
    model.images().push_back(image);
  }
  domain::frame::SparseImage orphan;
  orphan.set_camera_id(9);
  model.images().push_back(orphan);
  return model;
}

TEST(MaxLongSideAdvisorTest, GivesNoAdviceWithoutARasterizer) {
  EXPECT_FALSE(MaxLongSideAdvisor::Run(MakeModel(2, 64, 48), 1600, nullptr, nullptr).has_value());
}

TEST(MaxLongSideAdvisorTest, AnUnknownBudgetFits) {
  const SplatRasterizerWithCpuReference rasterizer;
  const std::optional<MaxLongSideAdvice> advice =
      MaxLongSideAdvisor::Run(MakeModel(3, 64, 48), 1600, nullptr, &rasterizer);
  ASSERT_TRUE(advice.has_value());
  EXPECT_TRUE(advice->fits());
  EXPECT_EQ(advice->view_count(), 3u);
  EXPECT_EQ(
      advice->gaussian_count(),
      static_cast<std::size_t>(domain::splat::OptimizationSettings::kDefaultMaxGaussianCount_));
  EXPECT_EQ(advice->budget_mebibytes(), 0);
}

TEST(MaxLongSideAdvisorTest, SuggestsALongSideAndReportsMebibytesWhenTheViewsDoNotFit) {
  constexpr std::size_t kBudgetMebibytes = 3900;
  const BudgetedRasterizer rasterizer(MakeBudget(kBudgetMebibytes << 20, true));
  const cache::ViewImageCache view_image_cache(std::size_t{2} << 30);
  const domain::frame::SparseModel model = MakeModel(200, 6000, 4000);
  const std::optional<MaxLongSideAdvice> advice =
      MaxLongSideAdvisor::Run(model, 0, &view_image_cache, &rasterizer);
  ASSERT_TRUE(advice.has_value());
  EXPECT_FALSE(advice->fits());
  EXPECT_EQ(advice->max_long_side(), domain::frame::StoredImageSizePolicy::kMaxLongSide_);
  EXPECT_EQ(advice->budget_mebibytes(), static_cast<long long>(kBudgetMebibytes));
  EXPECT_GT(advice->required_mebibytes(), advice->budget_mebibytes());
  const std::vector<std::pair<int, int>> sizes(
      200, geometry::LongSideLimitSizeCalculator::Run(
               6000, 4000, domain::frame::StoredImageSizePolicy::kMaxLongSide_));
  const geometry::MaxLongSideSuggestion expected = geometry::MaxLongSideSuggestionCalculator::Run(
      sizes, 0, advice->gaussian_count(), 3, std::size_t{2} << 30, rasterizer.memory_budget());
  EXPECT_EQ(advice->suggested_max_long_side(), expected.suggested_max_long_side());
  EXPECT_GT(advice->suggested_max_long_side(), 0);
}

}  // namespace phase::core::module
