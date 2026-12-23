#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_GAUSSIAN_PARAMETER_UPDATER_WITH_ADAM_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_GAUSSIAN_PARAMETER_UPDATER_WITH_ADAM_H_

#include "wrapped_external/eigen_dense_include.h"

#include "domain/splat/adam_optimizer_state.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/gaussian_set_gradients.h"
#include "domain/splat/optimization_settings.h"

namespace phase::core::geometry {

class GaussianParameterUpdaterWithAdam {
 public:
  static bool Run(const domain::splat::GaussianSetGradients& gradients,
                  const domain::splat::OptimizationLearningRates& learning_rates,
                  domain::splat::AdamOptimizerState* state, domain::splat::GaussianSet* gaussians);

 private:
  static bool AreInputsValid(const domain::splat::GaussianSetGradients& gradients,
                             const domain::splat::GaussianSet& gaussians,
                             const domain::splat::AdamOptimizerState& state);
  static void InitializeMoments(const domain::splat::GaussianSet& gaussians,
                                domain::splat::GaussianParameterMoments* moments);
  static void UpdateBlock(const Eigen::Ref<const Eigen::MatrixXf>& gradient, float learning_rate,
                          float first_bias_correction, float second_bias_correction,
                          Eigen::Ref<Eigen::MatrixXf> first_moment,
                          Eigen::Ref<Eigen::MatrixXf> second_moment,
                          Eigen::Ref<Eigen::MatrixXf> parameter);
  static void NormalizeRotations(Eigen::MatrixXf* rotations);

  static constexpr float kMinimumRotationNorm_ = 1e-12f;
};

}  // namespace phase::core::geometry

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_GAUSSIAN_PARAMETER_UPDATER_WITH_ADAM_H_
