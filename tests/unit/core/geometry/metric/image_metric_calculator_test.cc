#include "core/geometry/metric/image_metric_calculator.h"

#include <gtest/gtest.h>
#include <cmath>
#include <limits>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/rendered_image.h"

namespace phase::core::geometry {

static domain::frame::RenderedImage MakeConstantImage(int width, int height, float red, float green,
                                                      float blue) {
  domain::frame::RenderedImage image;
  image.set_red(Eigen::MatrixXf::Constant(height, width, red));
  image.set_green(Eigen::MatrixXf::Constant(height, width, green));
  image.set_blue(Eigen::MatrixXf::Constant(height, width, blue));
  return image;
}

TEST(ImageMetricCalculator, KnownDifferenceGivesExactMseAndPsnr) {
  const domain::frame::RenderedImage rendered = MakeConstantImage(4, 3, 0.5f, 0.5f, 0.5f);
  domain::frame::RenderedImage target = MakeConstantImage(4, 3, 0.5f, 0.5f, 0.5f);
  target.red().setConstant(0.6f);
  const ImageMetrics metrics = *ImageMetricCalculator::Run(rendered, target);
  const double difference = static_cast<double>(0.6f) - static_cast<double>(0.5f);
  const double expected_mse = difference * difference / 3.0;
  EXPECT_DOUBLE_EQ(metrics.mean_squared_error(), expected_mse);
  EXPECT_DOUBLE_EQ(metrics.peak_signal_to_noise_ratio(), -10.0 * std::log10(expected_mse));
}

TEST(ImageMetricCalculator, UniformErrorOfOneEighthMatchesClosedForm) {
  const domain::frame::RenderedImage rendered = MakeConstantImage(5, 2, 0.25f, 0.25f, 0.25f);
  const domain::frame::RenderedImage target = MakeConstantImage(5, 2, 0.125f, 0.125f, 0.125f);
  const ImageMetrics metrics = *ImageMetricCalculator::Run(rendered, target);
  EXPECT_DOUBLE_EQ(metrics.mean_squared_error(), 0.125 * 0.125);
  EXPECT_NEAR(metrics.peak_signal_to_noise_ratio(), 18.061799739838872, 1e-12);
}

TEST(ImageMetricCalculator, IdenticalImagesGiveInfinitePsnr) {
  const domain::frame::RenderedImage image = MakeConstantImage(3, 3, 0.1f, 0.2f, 0.3f);
  const ImageMetrics metrics = *ImageMetricCalculator::Run(image, image);
  EXPECT_EQ(metrics.mean_squared_error(), 0.0);
  EXPECT_EQ(metrics.peak_signal_to_noise_ratio(), std::numeric_limits<double>::infinity());
}

TEST(ImageMetricCalculator, RejectsMismatchedOrEmptyImages) {
  const domain::frame::RenderedImage small = MakeConstantImage(2, 2, 0.0f, 0.0f, 0.0f);
  const domain::frame::RenderedImage large = MakeConstantImage(3, 2, 0.0f, 0.0f, 0.0f);
  EXPECT_FALSE(ImageMetricCalculator::Run(small, large).has_value());
  EXPECT_FALSE(
      ImageMetricCalculator::Run(domain::frame::RenderedImage{}, domain::frame::RenderedImage{})
          .has_value());
}

TEST(ImageMetricCalculator, PeakSignalToNoiseRatioOfMeanSquaredErrorIsDecibels) {
  EXPECT_DOUBLE_EQ(ImageMetricCalculator::PeakSignalToNoiseRatio(0.01), 20.0);
  EXPECT_TRUE(std::isinf(ImageMetricCalculator::PeakSignalToNoiseRatio(0.0)));
}

}  // namespace phase::core::geometry
