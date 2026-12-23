#include "test_support/cpu_reference/loss_calculator_with_l1.h"

#include <gtest/gtest.h>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/rendered_image.h"

namespace phase::core::geometry {

static domain::frame::RenderedImage MakeImage(const Eigen::MatrixXf& red,
                                              const Eigen::MatrixXf& green,
                                              const Eigen::MatrixXf& blue) {
  domain::frame::RenderedImage image;
  image.set_red(red);
  image.set_green(green);
  image.set_blue(blue);
  return image;
}

TEST(LossCalculatorWithL1, KnownImagesGiveExactValueAndGradient) {
  Eigen::MatrixXf rendered_red(1, 2);
  rendered_red << 0.5f, 0.25f;
  Eigen::MatrixXf rendered_green(1, 2);
  rendered_green << 1.0f, 0.0f;
  Eigen::MatrixXf rendered_blue(1, 2);
  rendered_blue << 0.75f, 0.5f;
  Eigen::MatrixXf target_red(1, 2);
  target_red << 0.25f, 0.75f;
  Eigen::MatrixXf target_green(1, 2);
  target_green << 1.0f, 0.5f;
  Eigen::MatrixXf target_blue(1, 2);
  target_blue << 0.0f, 0.5f;
  domain::frame::RenderedImage rendered = MakeImage(rendered_red, rendered_green, rendered_blue);
  rendered.set_alpha(Eigen::MatrixXf::Ones(1, 2));
  const domain::frame::RenderedImage target = MakeImage(target_red, target_green, target_blue);

  const domain::frame::ImageLoss loss = *LossCalculatorWithL1::Run(rendered, target);
  EXPECT_DOUBLE_EQ(loss.value(), 2.0 / 6.0);
  const float scale = 1.0f / 6.0f;
  Eigen::MatrixXf expected_red(1, 2);
  expected_red << scale, -scale;
  Eigen::MatrixXf expected_green(1, 2);
  expected_green << 0.0f, -scale;
  Eigen::MatrixXf expected_blue(1, 2);
  expected_blue << scale, 0.0f;
  EXPECT_EQ(loss.gradient().red(), expected_red);
  EXPECT_EQ(loss.gradient().green(), expected_green);
  EXPECT_EQ(loss.gradient().blue(), expected_blue);
  EXPECT_EQ(loss.gradient().alpha().size(), 0);
}

TEST(LossCalculatorWithL1, IdenticalImagesGiveZeroLossAndGradient) {
  const Eigen::MatrixXf channel = Eigen::MatrixXf::Constant(3, 4, 0.3f);
  const domain::frame::RenderedImage image = MakeImage(channel, channel, channel);
  const domain::frame::ImageLoss loss = *LossCalculatorWithL1::Run(image, image);
  EXPECT_EQ(loss.value(), 0.0);
  EXPECT_TRUE(loss.gradient().red().isZero(0.0f));
  EXPECT_TRUE(loss.gradient().green().isZero(0.0f));
  EXPECT_TRUE(loss.gradient().blue().isZero(0.0f));
}

TEST(LossCalculatorWithL1, RejectsEmptyOrMismatchedImages) {
  const Eigen::MatrixXf channel = Eigen::MatrixXf::Zero(2, 2);
  const Eigen::MatrixXf smaller = Eigen::MatrixXf::Zero(2, 1);
  EXPECT_EQ(LossCalculatorWithL1::Run(MakeImage(channel, channel, channel),
                                      MakeImage(channel, smaller, channel)),
            nullptr);
  const Eigen::MatrixXf empty;
  EXPECT_EQ(
      LossCalculatorWithL1::Run(MakeImage(empty, empty, empty), MakeImage(empty, empty, empty)),
      nullptr);
}

}  // namespace phase::core::geometry
