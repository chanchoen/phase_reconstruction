#include "core/ports/reconstruction/depth_estimator_factory.h"

#include <gtest/gtest.h>

#include <memory>

#include "test_support/fixed_depth_estimator.h"

namespace phase::core::ports {

TEST(DepthModelTest, StartsWithoutAnEstimatorAndKeepsTheValuesItIsGiven) {
  DepthModel model;
  EXPECT_EQ(model.estimator(), nullptr);
  EXPECT_TRUE(model.identity().empty());
  EXPECT_TRUE(model.reason().empty());
  const std::shared_ptr<DepthEstimator> estimator =
      std::make_shared<test_support::FixedDepthEstimator>(2, 2, 1.0f);
  model.set_estimator(estimator);
  model.set_identity("contract:hash");
  model.set_reason("why");
  EXPECT_EQ(model.estimator(), estimator);
  EXPECT_EQ(model.identity(), "contract:hash");
  EXPECT_EQ(model.reason(), "why");
}

}  // namespace phase::core::ports
