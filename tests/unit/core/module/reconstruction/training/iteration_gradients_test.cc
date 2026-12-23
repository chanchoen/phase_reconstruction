#include "core/module/reconstruction/training/iteration_gradients.h"

#include <gtest/gtest.h>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::module {

TEST(IterationGradientsTest, StartsAtTheFirstViewWithoutGradients) {
  const IterationGradients iteration_gradients;
  EXPECT_EQ(iteration_gradients.view_index(), 0);
  EXPECT_EQ(iteration_gradients.loss().value(), 0.0);
  EXPECT_EQ(iteration_gradients.peak_signal_to_noise_ratio(), 0.0);
  EXPECT_EQ(iteration_gradients.gradients().positions().size(), 0);
}

TEST(IterationGradientsTest, KeepsTheFieldsItIsGiven) {
  domain::frame::PhotometricLoss loss;
  loss.set_value(0.25);
  domain::splat::GaussianSetGradients gradients;
  gradients.set_positions(Eigen::MatrixXf::Ones(2, 3));
  IterationGradients iteration_gradients;
  iteration_gradients.set_view_index(4);
  iteration_gradients.set_loss(loss);
  iteration_gradients.set_peak_signal_to_noise_ratio(31.5);
  iteration_gradients.set_gradients(gradients);
  EXPECT_EQ(iteration_gradients.view_index(), 4);
  EXPECT_EQ(iteration_gradients.loss().value(), 0.25);
  EXPECT_EQ(iteration_gradients.peak_signal_to_noise_ratio(), 31.5);
  EXPECT_EQ(iteration_gradients.gradients().positions(), Eigen::MatrixXf::Ones(2, 3));
}

TEST(IterationGradientsTest, EditsTheLossAndTheGradientsInPlace) {
  IterationGradients iteration_gradients;
  iteration_gradients.loss().set_l1_value(0.5);
  iteration_gradients.gradients().positions() = Eigen::MatrixXf::Zero(3, 3);
  EXPECT_EQ(iteration_gradients.loss().l1_value(), 0.5);
  EXPECT_EQ(iteration_gradients.gradients().positions().rows(), 3);
}

}  // namespace phase::core::module
