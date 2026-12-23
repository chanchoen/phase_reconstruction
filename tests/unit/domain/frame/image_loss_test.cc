#include "domain/frame/image_loss.h"

#include <gtest/gtest.h>

#include <limits>

namespace phase::domain::frame {

TEST(ImageLossTest, StartsAtZeroWithAnEmptyGradient) {
  const ImageLoss loss;
  EXPECT_DOUBLE_EQ(loss.value(), 0.0);
  EXPECT_EQ(loss.gradient().red().size(), 0);
  EXPECT_TRUE(loss.IsValid());
}

TEST(ImageLossTest, KeepsTheFieldsItIsGiven) {
  RenderedImage gradient;
  gradient.set_red(Eigen::MatrixXf::Ones(2, 3));
  ImageLoss loss;
  loss.set_value(0.75);
  loss.set_gradient(gradient);
  EXPECT_DOUBLE_EQ(loss.value(), 0.75);
  EXPECT_EQ(loss.gradient().red(), Eigen::MatrixXf::Ones(2, 3));
  loss.gradient().set_red(Eigen::MatrixXf());
  EXPECT_EQ(loss.gradient().red().size(), 0);
}

TEST(ImageLossTest, NeedsAFiniteValueAndAValidGradient) {
  ImageLoss loss;
  loss.set_value(std::numeric_limits<double>::infinity());
  EXPECT_FALSE(loss.IsValid());
  loss.set_value(1.0);
  loss.gradient().set_red(Eigen::MatrixXf::Zero(2, 2));
  EXPECT_FALSE(loss.IsValid());
}

}  // namespace phase::domain::frame
