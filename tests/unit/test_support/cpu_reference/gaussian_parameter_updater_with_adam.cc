#include "test_support/cpu_reference/gaussian_parameter_updater_with_adam.h"

#include <cmath>

namespace phase::core::geometry {

bool GaussianParameterUpdaterWithAdam::Run(
    const domain::splat::GaussianSetGradients& gradients,
    const domain::splat::OptimizationLearningRates& learning_rates,
    domain::splat::AdamOptimizerState* state, domain::splat::GaussianSet* gaussians) {
  if (state == nullptr || gaussians == nullptr) {
    return false;
  }
  if (!gaussians->IsValid()) {
    return false;
  }
  if (!state->IsStarted()) {
    InitializeMoments(*gaussians, &state->first_moments());
    InitializeMoments(*gaussians, &state->second_moments());
    state->set_step_count(0);
  }
  if (!AreInputsValid(gradients, *gaussians, *state)) {
    return false;
  }

  state->set_step_count(state->step_count() + 1);
  const double step = static_cast<double>(state->step_count());
  const float first_bias_correction = static_cast<float>(
      1.0 - std::pow(static_cast<double>(domain::splat::AdamHyperparameters::kBeta1_), step));
  const float second_bias_correction = static_cast<float>(
      1.0 - std::pow(static_cast<double>(domain::splat::AdamHyperparameters::kBeta2_), step));

  domain::splat::GaussianParameterMoments& first = state->first_moments();
  domain::splat::GaussianParameterMoments& second = state->second_moments();
  UpdateBlock(gradients.positions(), learning_rates.position(), first_bias_correction,
              second_bias_correction, first.positions(), second.positions(),
              gaussians->positions());
  UpdateBlock(gradients.log_scales(), learning_rates.log_scale(), first_bias_correction,
              second_bias_correction, first.log_scales(), second.log_scales(),
              gaussians->log_scales());
  UpdateBlock(gradients.rotations(), learning_rates.rotation(), first_bias_correction,
              second_bias_correction, first.rotations(), second.rotations(),
              gaussians->rotations());
  UpdateBlock(gradients.logit_opacities(), learning_rates.logit_opacity(), first_bias_correction,
              second_bias_correction, first.logit_opacities(), second.logit_opacities(),
              gaussians->logit_opacities());

  const Eigen::Index sh_columns = gaussians->sh_coefficients().cols();
  const Eigen::Index dc_columns = 3;
  const Eigen::Index rest_columns = sh_columns - dc_columns;
  UpdateBlock(gradients.sh_coefficients().leftCols(dc_columns), learning_rates.sh_dc(),
              first_bias_correction, second_bias_correction,
              first.sh_coefficients().leftCols(dc_columns),
              second.sh_coefficients().leftCols(dc_columns),
              gaussians->sh_coefficients().leftCols(dc_columns));
  if (rest_columns > 0) {
    UpdateBlock(gradients.sh_coefficients().rightCols(rest_columns), learning_rates.sh_rest(),
                first_bias_correction, second_bias_correction,
                first.sh_coefficients().rightCols(rest_columns),
                second.sh_coefficients().rightCols(rest_columns),
                gaussians->sh_coefficients().rightCols(rest_columns));
  }

  NormalizeRotations(&gaussians->rotations());
  return true;
}

bool GaussianParameterUpdaterWithAdam::AreInputsValid(
    const domain::splat::GaussianSetGradients& gradients,
    const domain::splat::GaussianSet& gaussians, const domain::splat::AdamOptimizerState& state) {
  const Eigen::Index count = gaussians.size();
  const Eigen::Index sh_columns = gaussians.sh_coefficients().cols();
  const bool gradients_match =
      gradients.positions().rows() == count && gradients.positions().cols() == 3 &&
      gradients.log_scales().rows() == count && gradients.log_scales().cols() == 3 &&
      gradients.rotations().rows() == count && gradients.rotations().cols() == 4 &&
      gradients.logit_opacities().size() == count && gradients.sh_coefficients().rows() == count &&
      gradients.sh_coefficients().cols() == sh_columns;
  if (!gradients_match) {
    return false;
  }
  bool moments_match = true;
  for (const auto* moments : {&state.first_moments(), &state.second_moments()}) {
    moments_match = moments_match && moments->positions().rows() == count &&
                    moments->log_scales().rows() == count && moments->rotations().rows() == count &&
                    moments->logit_opacities().size() == count &&
                    moments->sh_coefficients().rows() == count &&
                    moments->sh_coefficients().cols() == sh_columns;
  }
  return moments_match;
}

void GaussianParameterUpdaterWithAdam::InitializeMoments(
    const domain::splat::GaussianSet& gaussians, domain::splat::GaussianParameterMoments* moments) {
  const Eigen::Index count = gaussians.size();
  moments->positions() = Eigen::MatrixXf::Zero(count, 3);
  moments->log_scales() = Eigen::MatrixXf::Zero(count, 3);
  moments->rotations() = Eigen::MatrixXf::Zero(count, 4);
  moments->logit_opacities() = Eigen::VectorXf::Zero(count);
  moments->sh_coefficients() = Eigen::MatrixXf::Zero(count, gaussians.sh_coefficients().cols());
}

void GaussianParameterUpdaterWithAdam::UpdateBlock(
    const Eigen::Ref<const Eigen::MatrixXf>& gradient, float learning_rate,
    float first_bias_correction, float second_bias_correction,
    Eigen::Ref<Eigen::MatrixXf> first_moment, Eigen::Ref<Eigen::MatrixXf> second_moment,
    Eigen::Ref<Eigen::MatrixXf> parameter) {
  for (Eigen::Index col = 0; col < gradient.cols(); ++col) {
    for (Eigen::Index row = 0; row < gradient.rows(); ++row) {
      const float value = gradient(row, col);
      float& first = first_moment(row, col);
      float& second = second_moment(row, col);
      first = domain::splat::AdamHyperparameters::kBeta1_ * first +
              (1.0f - domain::splat::AdamHyperparameters::kBeta1_) * value;
      second = domain::splat::AdamHyperparameters::kBeta2_ * second +
               (1.0f - domain::splat::AdamHyperparameters::kBeta2_) * value * value;
      const float corrected_first = first / first_bias_correction;
      const float corrected_second = second / second_bias_correction;
      parameter(row, col) -=
          learning_rate * corrected_first /
          (std::sqrt(corrected_second) + domain::splat::AdamHyperparameters::kEpsilon_);
    }
  }
}

void GaussianParameterUpdaterWithAdam::NormalizeRotations(Eigen::MatrixXf* rotations) {
  for (Eigen::Index row = 0; row < rotations->rows(); ++row) {
    const float norm = rotations->row(row).norm();
    if (norm > kMinimumRotationNorm_ && std::isfinite(norm)) {
      rotations->row(row) /= norm;
    }
  }
}

}  // namespace phase::core::geometry
