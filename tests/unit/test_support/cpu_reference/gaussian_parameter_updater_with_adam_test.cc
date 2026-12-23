#include "test_support/cpu_reference/gaussian_parameter_updater_with_adam.h"

#include <gtest/gtest.h>
#include <cmath>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/splat/gaussian_set.h"
#include "domain/splat/gaussian_set_gradients.h"

namespace phase::core::geometry {

static domain::splat::GaussianSet MakeZeroSet(int count, int sh_degree) {
  domain::splat::GaussianSet gaussians;
  gaussians.set_sh_degree(sh_degree);
  gaussians.positions() = Eigen::MatrixXf::Zero(count, 3);
  gaussians.log_scales() = Eigen::MatrixXf::Zero(count, 3);
  gaussians.rotations() = Eigen::MatrixXf::Zero(count, 4);
  gaussians.rotations().col(0).setOnes();
  gaussians.logit_opacities() = Eigen::VectorXf::Zero(count);
  gaussians.sh_coefficients() = Eigen::MatrixXf::Zero(count, 3 * (sh_degree + 1) * (sh_degree + 1));
  return gaussians;
}

static domain::splat::GaussianSetGradients MakeZeroGradients(
    const domain::splat::GaussianSet& gaussians) {
  domain::splat::GaussianSetGradients gradients;
  gradients.positions() = Eigen::MatrixXf::Zero(gaussians.size(), 3);
  gradients.log_scales() = Eigen::MatrixXf::Zero(gaussians.size(), 3);
  gradients.rotations() = Eigen::MatrixXf::Zero(gaussians.size(), 4);
  gradients.logit_opacities() = Eigen::VectorXf::Zero(gaussians.size());
  gradients.sh_coefficients() =
      Eigen::MatrixXf::Zero(gaussians.size(), gaussians.sh_coefficients().cols());
  gradients.mean_pixels() = Eigen::MatrixXf::Zero(gaussians.size(), 2);
  return gradients;
}

TEST(GaussianParameterUpdaterWithAdam, FirstTwoStepsMatchHandComputedMoments) {
  domain::splat::GaussianSet gaussians = MakeZeroSet(1, 0);
  domain::splat::GaussianSetGradients gradients = MakeZeroGradients(gaussians);
  domain::splat::OptimizationLearningRates learning_rates;
  learning_rates.set_position(0.1f);
  domain::splat::AdamOptimizerState state;

  gradients.positions()(0, 0) = 2.0f;
  GaussianParameterUpdaterWithAdam::Run(gradients, learning_rates, &state, &gaussians);
  EXPECT_EQ(state.step_count(), 1);
  EXPECT_NEAR(state.first_moments().positions()(0, 0), 0.2f, 1e-7f);
  EXPECT_NEAR(state.second_moments().positions()(0, 0), 0.004f, 1e-7f);
  EXPECT_NEAR(gaussians.positions()(0, 0), -0.1f, 1e-6f);

  gradients.positions()(0, 0) = -1.0f;
  GaussianParameterUpdaterWithAdam::Run(gradients, learning_rates, &state, &gaussians);
  EXPECT_EQ(state.step_count(), 2);
  EXPECT_NEAR(state.first_moments().positions()(0, 0), 0.08f, 1e-7f);
  EXPECT_NEAR(state.second_moments().positions()(0, 0), 0.004996f, 1e-7f);
  EXPECT_NEAR(gaussians.positions()(0, 0), -0.126633704f, 1e-6f);
  EXPECT_EQ(gaussians.positions()(0, 1), 0.0f);
  EXPECT_EQ(state.first_moments().positions()(0, 1), 0.0f);
}

TEST(GaussianParameterUpdaterWithAdam, QuadraticConvergesToMinimum) {
  domain::splat::GaussianSet gaussians = MakeZeroSet(1, 0);
  gaussians.positions()(0, 2) = 1.0f;
  const float curvature = 3.0f;
  const float minimum = -0.5f;
  domain::splat::OptimizationLearningRates learning_rates;
  domain::splat::AdamOptimizerState state;
  for (int iteration = 0; iteration < 3000; ++iteration) {
    learning_rates.set_position(0.05f * std::pow(0.001f, static_cast<float>(iteration) / 3000.0f));
    domain::splat::GaussianSetGradients gradients = MakeZeroGradients(gaussians);
    gradients.positions()(0, 2) = curvature * (gaussians.positions()(0, 2) - minimum);
    GaussianParameterUpdaterWithAdam::Run(gradients, learning_rates, &state, &gaussians);
  }
  EXPECT_NEAR(gaussians.positions()(0, 2), minimum, 1e-3f);
}

TEST(GaussianParameterUpdaterWithAdam, PerGroupRatesApplyToCorrectSlices) {
  domain::splat::GaussianSet gaussians = MakeZeroSet(2, 1);
  domain::splat::GaussianSetGradients gradients = MakeZeroGradients(gaussians);
  gradients.positions().setOnes();
  gradients.log_scales().setOnes();
  gradients.rotations().col(1).setOnes();
  gradients.logit_opacities().setOnes();
  gradients.sh_coefficients().setOnes();
  domain::splat::OptimizationLearningRates learning_rates;
  learning_rates.set_position(0.1f);
  learning_rates.set_log_scale(0.2f);
  learning_rates.set_rotation(0.3f);
  learning_rates.set_logit_opacity(0.4f);
  learning_rates.set_sh_dc(0.5f);
  learning_rates.set_sh_rest(0.6f);
  domain::splat::AdamOptimizerState state;
  GaussianParameterUpdaterWithAdam::Run(gradients, learning_rates, &state, &gaussians);

  for (Eigen::Index row = 0; row < 2; ++row) {
    for (Eigen::Index axis = 0; axis < 3; ++axis) {
      EXPECT_NEAR(gaussians.positions()(row, axis), -0.1f, 1e-6f);
      EXPECT_NEAR(gaussians.log_scales()(row, axis), -0.2f, 1e-6f);
    }
    EXPECT_NEAR(gaussians.logit_opacities()(row), -0.4f, 1e-6f);
    for (Eigen::Index column = 0; column < 3; ++column) {
      EXPECT_NEAR(gaussians.sh_coefficients()(row, column), -0.5f, 1e-6f);
    }
    for (Eigen::Index column = 3; column < 12; ++column) {
      EXPECT_NEAR(gaussians.sh_coefficients()(row, column), -0.6f, 1e-6f);
    }
    EXPECT_NEAR(gaussians.rotations().row(row).norm(), 1.0f, 1e-6f);
    EXPECT_NEAR(gaussians.rotations()(row, 1) / gaussians.rotations()(row, 0), -0.3f, 1e-6f);
    EXPECT_EQ(gaussians.rotations()(row, 2), 0.0f);
    EXPECT_EQ(gaussians.rotations()(row, 3), 0.0f);
  }
}

TEST(GaussianParameterUpdaterWithAdam, ZeroGradientLeavesParametersUnchanged) {
  domain::splat::GaussianSet gaussians = MakeZeroSet(3, 2);
  gaussians.positions().setConstant(0.7f);
  const domain::splat::GaussianSet original = gaussians;
  domain::splat::AdamOptimizerState state;
  GaussianParameterUpdaterWithAdam::Run(
      MakeZeroGradients(gaussians), domain::splat::OptimizationLearningRates{}, &state, &gaussians);
  EXPECT_EQ(gaussians.positions(), original.positions());
  EXPECT_EQ(gaussians.sh_coefficients(), original.sh_coefficients());
  EXPECT_EQ(gaussians.rotations(), original.rotations());
}

TEST(GaussianParameterUpdaterWithAdam, RejectsMismatchedShapes) {
  domain::splat::GaussianSet gaussians = MakeZeroSet(2, 0);
  domain::splat::GaussianSetGradients gradients = MakeZeroGradients(gaussians);
  gradients.positions().resize(1, 3);
  domain::splat::AdamOptimizerState state;
  EXPECT_FALSE(GaussianParameterUpdaterWithAdam::Run(
      gradients, domain::splat::OptimizationLearningRates{}, &state, &gaussians));

  domain::splat::AdamOptimizerState started_state;
  GaussianParameterUpdaterWithAdam::Run(MakeZeroGradients(gaussians),
                                        domain::splat::OptimizationLearningRates{}, &started_state,
                                        &gaussians);
  domain::splat::GaussianSet larger = MakeZeroSet(3, 0);
  EXPECT_FALSE(GaussianParameterUpdaterWithAdam::Run(MakeZeroGradients(larger),
                                                     domain::splat::OptimizationLearningRates{},
                                                     &started_state, &larger));
  EXPECT_FALSE(GaussianParameterUpdaterWithAdam::Run(MakeZeroGradients(gaussians),
                                                     domain::splat::OptimizationLearningRates{},
                                                     nullptr, &gaussians));
}

}  // namespace phase::core::geometry
