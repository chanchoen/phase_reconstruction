#include "domain/splat/gaussian_set_gradients.h"

#include <gtest/gtest.h>

namespace phase::domain::splat {

static GaussianSetGradients GradientsOf(Eigen::Index count) {
  GaussianSetGradients gradients;
  gradients.set_positions(Eigen::MatrixXf::Zero(count, 3));
  gradients.set_log_scales(Eigen::MatrixXf::Zero(count, 3));
  gradients.set_rotations(Eigen::MatrixXf::Zero(count, 4));
  gradients.set_logit_opacities(Eigen::VectorXf::Zero(count));
  gradients.set_sh_coefficients(Eigen::MatrixXf::Zero(count, 3));
  return gradients;
}

TEST(GaussianSetGradientsTest, StartsEmptyWithAZeroPoseGradient) {
  const GaussianSetGradients gradients;
  EXPECT_EQ(gradients.positions().size(), 0);
  EXPECT_EQ(gradients.log_scales().size(), 0);
  EXPECT_EQ(gradients.rotations().size(), 0);
  EXPECT_EQ(gradients.logit_opacities().size(), 0);
  EXPECT_EQ(gradients.sh_coefficients().size(), 0);
  EXPECT_EQ(gradients.mean_pixels().size(), 0);
  EXPECT_TRUE(gradients.camera_pose().isZero());
}

TEST(GaussianSetGradientsTest, KeepsTheFieldsItIsGiven) {
  const Eigen::MatrixXf positions = Eigen::MatrixXf::Constant(2, 3, 1.0f);
  const Eigen::MatrixXf log_scales = Eigen::MatrixXf::Constant(2, 3, 2.0f);
  const Eigen::MatrixXf rotations = Eigen::MatrixXf::Constant(2, 4, 3.0f);
  const Eigen::VectorXf logit_opacities = Eigen::VectorXf::Constant(2, 4.0f);
  const Eigen::MatrixXf sh_coefficients = Eigen::MatrixXf::Constant(2, 12, 5.0f);
  const Eigen::MatrixXf mean_pixels = Eigen::MatrixXf::Constant(2, 2, 6.0f);
  const frame::CameraPoseVector camera_pose = frame::CameraPoseVector::Constant(7.0f);
  GaussianSetGradients gradients;
  gradients.set_positions(positions);
  gradients.set_log_scales(log_scales);
  gradients.set_rotations(rotations);
  gradients.set_logit_opacities(logit_opacities);
  gradients.set_sh_coefficients(sh_coefficients);
  gradients.set_mean_pixels(mean_pixels);
  gradients.set_camera_pose(camera_pose);
  EXPECT_EQ(gradients.positions(), positions);
  EXPECT_EQ(gradients.log_scales(), log_scales);
  EXPECT_EQ(gradients.rotations(), rotations);
  EXPECT_EQ(gradients.logit_opacities(), logit_opacities);
  EXPECT_EQ(gradients.sh_coefficients(), sh_coefficients);
  EXPECT_EQ(gradients.mean_pixels(), mean_pixels);
  EXPECT_EQ(gradients.camera_pose(), camera_pose);
  gradients.camera_pose()(0) = 1.0f;
  gradients.positions()(1, 2) = 8.0f;
  EXPECT_FLOAT_EQ(gradients.camera_pose()(0), 1.0f);
  EXPECT_FLOAT_EQ(gradients.positions()(1, 2), 8.0f);
}

TEST(GaussianSetGradientsTest, IsValidWhenEveryParameterHasARowPerGaussian) {
  GaussianSetGradients gradients = GradientsOf(3);
  EXPECT_TRUE(gradients.IsValid());
  gradients.set_mean_pixels(Eigen::MatrixXf::Zero(3, 2));
  EXPECT_TRUE(gradients.IsValid());
  gradients.set_mean_pixels(Eigen::MatrixXf::Zero(2, 2));
  EXPECT_FALSE(gradients.IsValid());
  gradients = GradientsOf(3);
  gradients.set_rotations(Eigen::MatrixXf::Zero(3, 3));
  EXPECT_FALSE(gradients.IsValid());
  gradients = GradientsOf(3);
  gradients.set_logit_opacities(Eigen::VectorXf::Zero(2));
  EXPECT_FALSE(gradients.IsValid());
}

}  // namespace phase::domain::splat
