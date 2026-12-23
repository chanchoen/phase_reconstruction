#include "core/ports/reconstruction/depth_estimator.h"

#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <vector>

#include "test_support/fixed_depth_estimator.h"

namespace phase::core::ports {

TEST(EstimatedDepthTest, StartsEmptyAndKeepsTheMapsItIsGiven) {
  EstimatedDepth estimate;
  EXPECT_EQ(estimate.depth().size(), 0);
  EXPECT_EQ(estimate.confidence().size(), 0);
  estimate.set_depth(Eigen::MatrixXf::Constant(3, 4, 2.0f));
  estimate.confidence() = Eigen::MatrixXf::Constant(3, 4, 0.5f);
  EXPECT_EQ(estimate.depth().rows(), 3);
  EXPECT_EQ(estimate.depth().cols(), 4);
  EXPECT_FLOAT_EQ(estimate.depth()(2, 3), 2.0f);
  EXPECT_FLOAT_EQ(estimate.confidence()(0, 0), 0.5f);
}

TEST(DepthEstimatorTest, RefusesAMissingOrEmptyImageBeforeTheBackendRuns) {
  ::phase::test_support::FixedDepthEstimator estimator(4, 3, 1.0f);

  EXPECT_THROW(estimator.Estimate({nullptr}), std::invalid_argument);
  EXPECT_THROW(estimator.Estimate({std::make_shared<const domain::frame::RgbImage>()}),
               std::invalid_argument);
  EXPECT_TRUE(estimator.call_sizes().empty());
}

TEST(DepthEstimatorTest, PassesValidImagesToTheBackend) {
  ::phase::test_support::FixedDepthEstimator estimator(4, 3, 1.0f);
  std::shared_ptr<domain::frame::RgbImage> image = std::make_shared<domain::frame::RgbImage>();
  image->set_width(2);
  image->set_height(2);
  image->pixels().assign(2 * 2 * domain::frame::RgbImage::kChannelCount_, 0);

  const std::vector<EstimatedDepth> estimates = estimator.Estimate({image});

  ASSERT_EQ(estimates.size(), 1u);
  EXPECT_EQ(estimator.call_sizes(), std::vector<std::size_t>{1});
}

}  // namespace phase::core::ports
