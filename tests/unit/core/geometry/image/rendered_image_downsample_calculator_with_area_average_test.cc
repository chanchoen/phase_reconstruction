#include "core/geometry/image/rendered_image_downsample_calculator_with_area_average.h"

#include <gtest/gtest.h>

namespace phase::core::geometry {

TEST(RenderedImageDownsampleCalculatorWithAreaAverageTest, AveragesEveryChannel) {
  domain::frame::RenderedImage image;
  image.set_red(Eigen::MatrixXf::Constant(4, 6, 0.2f));
  image.set_green(Eigen::MatrixXf::Constant(4, 6, 0.4f));
  image.set_blue(Eigen::MatrixXf::Constant(4, 6, 0.6f));
  image.blue()(0, 0) = 1.4f;
  const std::shared_ptr<domain::frame::RenderedImage> small =
      RenderedImageDownsampleCalculatorWithAreaAverage::Run(image, 3);
  ASSERT_NE(small, nullptr);
  EXPECT_EQ(small->red().rows(), 2);
  EXPECT_EQ(small->red().cols(), 3);
  EXPECT_TRUE(small->IsValid());
  EXPECT_EQ(small->alpha().size(), 0);
  EXPECT_NEAR(small->red()(1, 2), 0.2f, 1e-6f);
  EXPECT_NEAR(small->green()(0, 0), 0.4f, 1e-6f);
  EXPECT_NEAR(small->blue()(0, 0), 0.8f, 1e-6f);
}

TEST(RenderedImageDownsampleCalculatorWithAreaAverageTest, KeepsAlphaAndRejectsInvalidInput) {
  domain::frame::RenderedImage image;
  image.set_red(Eigen::MatrixXf::Zero(2, 2));
  image.set_green(Eigen::MatrixXf::Zero(2, 2));
  image.set_blue(Eigen::MatrixXf::Zero(2, 2));
  image.set_alpha(Eigen::MatrixXf::Ones(2, 2));
  const std::shared_ptr<domain::frame::RenderedImage> small =
      RenderedImageDownsampleCalculatorWithAreaAverage::Run(image, 1);
  ASSERT_NE(small, nullptr);
  EXPECT_EQ(small->alpha().size(), 1);
  EXPECT_NEAR(small->alpha()(0, 0), 1.0f, 1e-6f);
  EXPECT_EQ(RenderedImageDownsampleCalculatorWithAreaAverage::Run(image, 0), nullptr);
  image.green().resize(1, 2);
  EXPECT_EQ(RenderedImageDownsampleCalculatorWithAreaAverage::Run(image, 1), nullptr);
}

}  // namespace phase::core::geometry
