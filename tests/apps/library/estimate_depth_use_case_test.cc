#include "apps/library/estimate_depth_use_case.h"

#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <string>

#include "core/cache/view_image_cache.h"
#include "core/ports/common/null_progress_reporter.h"
#include "test_support/fixed_depth_estimator.h"

namespace phase::apps::library {

TEST(EstimateDepthUseCaseTest, SaysWhyTheDepthModelCannotBeLoaded) {
  core::cache::ViewImageCache cache(1 << 20);
  phase::test_support::FixedDepthEstimatorFactory factory(nullptr, "no model file");
  std::string failure;
  try {
    EstimateDepthUseCase::Run(core::module::PoseSolveWithSfmResult(), factory, cache,
                              std::make_shared<core::ports::NullProgressReporter>(), {});
  } catch (const std::runtime_error& error) {
    failure = error.what();
  }
  EXPECT_EQ(failure, "The depth model could not be loaded: no model file");
}

}  // namespace phase::apps::library
