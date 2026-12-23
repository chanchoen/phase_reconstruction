#include "apps/library/optimize_gaussians_use_case.h"

#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/geometry/optimization/optimization_quality_settings_calculator.h"
#include "core/ports/common/null_progress_reporter.h"
#include "core/ports/reconstruction/splat_rasterizer_backend.h"

namespace phase::apps::library {

class FailingSplatRasterizerFactory final : public core::ports::SplatRasterizerFactory {
 public:
  std::shared_ptr<core::ports::SplatRasterizerBackend> Create() override { return nullptr; }
};

TEST(OptimizeGaussiansUseCaseTest, SaysThatNoDeviceMeetsTheTrainingBaseline) {
  FailingSplatRasterizerFactory rasterizer_factory;
  std::string failure;
  try {
    OptimizeGaussiansUseCase::Run(
        domain::splat::OptimizationQuality::kDraft,
        core::geometry::OptimizationQualitySettingsCalculator::kDefaultIterationsPerView_,
        domain::splat::GaussianSet(), std::vector<domain::frame::OptimizationView>(),
        rasterizer_factory, std::make_shared<core::cache::ViewImageCache>(1 << 20),
        std::make_shared<core::ports::NullProgressReporter>(), {});
  } catch (const std::runtime_error& error) {
    failure = error.what();
  }
  EXPECT_EQ(failure, OptimizeGaussiansUseCase::kNoDeviceMessage_);
}

}  // namespace phase::apps::library
