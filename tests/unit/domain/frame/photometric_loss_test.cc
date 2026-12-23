#include "domain/frame/photometric_loss.h"

#include <gtest/gtest.h>

#include <limits>

namespace phase::domain::frame {

TEST(PhotometricLossTest, StartsAtZeroWithAnEmptyGradient) {
  const PhotometricLoss loss;
  EXPECT_DOUBLE_EQ(loss.value(), 0.0);
  EXPECT_DOUBLE_EQ(loss.l1_value(), 0.0);
  EXPECT_DOUBLE_EQ(loss.dssim_value(), 0.0);
  EXPECT_DOUBLE_EQ(loss.mean_squared_error(), 0.0);
  EXPECT_EQ(loss.gradient().red().size(), 0);
  EXPECT_TRUE(loss.IsValid());
}

TEST(PhotometricLossTest, KeepsTheFieldsItIsGiven) {
  RenderedImage gradient;
  gradient.set_green(Eigen::MatrixXf::Ones(1, 2));
  PhotometricLoss loss;
  loss.set_value(0.5);
  loss.set_l1_value(0.25);
  loss.set_dssim_value(0.125);
  loss.set_mean_squared_error(0.0625);
  loss.set_gradient(gradient);
  EXPECT_DOUBLE_EQ(loss.value(), 0.5);
  EXPECT_DOUBLE_EQ(loss.l1_value(), 0.25);
  EXPECT_DOUBLE_EQ(loss.dssim_value(), 0.125);
  EXPECT_DOUBLE_EQ(loss.mean_squared_error(), 0.0625);
  EXPECT_EQ(loss.gradient().green(), Eigen::MatrixXf::Ones(1, 2));
}

TEST(PhotometricLossTest, NeedsFiniteTermsAndAValidGradient) {
  PhotometricLoss loss;
  loss.set_l1_value(std::numeric_limits<double>::quiet_NaN());
  EXPECT_FALSE(loss.IsValid());
  loss.set_l1_value(0.0);
  loss.set_dssim_value(std::numeric_limits<double>::infinity());
  EXPECT_FALSE(loss.IsValid());
  loss.set_dssim_value(0.0);
  loss.gradient().set_blue(Eigen::MatrixXf::Zero(1, 1));
  EXPECT_FALSE(loss.IsValid());
}

}  // namespace phase::domain::frame
