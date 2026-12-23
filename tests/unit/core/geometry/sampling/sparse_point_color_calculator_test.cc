#include "core/geometry/sampling/sparse_point_color_calculator.h"

#include <gtest/gtest.h>

#include <cstdint>

#include "domain/frame/rendered_image.h"

namespace phase::core::geometry {

static domain::frame::RenderedImage TwoPixelImage() {
  domain::frame::RenderedImage image;
  image.red().resize(1, 2);
  image.green().resize(1, 2);
  image.blue().resize(1, 2);
  image.red() << 0.0f, 1.0f;
  image.green() << 0.5f, 2.0f;
  image.blue() << -1.0f, 0.25f;
  return image;
}

TEST(SparsePointColorCalculator, ReadsThePixelUnderTheNormalizedPositionAsBytes) {
  const domain::frame::RenderedImage image = TwoPixelImage();
  const Eigen::Matrix<std::uint8_t, 1, 3> left =
      SparsePointColorCalculator::Run(image, Eigen::Vector2f(0.25f, 0.5f));
  EXPECT_EQ(left(0), 0);
  EXPECT_EQ(left(1), 128);
  EXPECT_EQ(left(2), 0) << "a negative value clamps to 0";
  const Eigen::Matrix<std::uint8_t, 1, 3> right =
      SparsePointColorCalculator::Run(image, Eigen::Vector2f(0.75f, 0.5f));
  EXPECT_EQ(right(0), 255);
  EXPECT_EQ(right(1), 255) << "a value above 1 clamps to 255";
  EXPECT_EQ(right(2), 64);
}

TEST(SparsePointColorCalculator, ClampsPositionsOutsideTheImageAndGivesBlackForNoImage) {
  const domain::frame::RenderedImage image = TwoPixelImage();
  EXPECT_EQ(SparsePointColorCalculator::Run(image, Eigen::Vector2f(-3.0f, -3.0f))(0), 0);
  EXPECT_EQ(SparsePointColorCalculator::Run(image, Eigen::Vector2f(5.0f, 5.0f))(0), 255);
  const Eigen::Matrix<std::uint8_t, 1, 3> none =
      SparsePointColorCalculator::Run(domain::frame::RenderedImage(), Eigen::Vector2f(0.5f, 0.5f));
  EXPECT_EQ(none, (Eigen::Matrix<std::uint8_t, 1, 3>::Zero()));
}

}  // namespace phase::core::geometry
