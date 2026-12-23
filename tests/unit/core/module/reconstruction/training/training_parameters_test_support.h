#ifndef TEST_UNIT_CORE_MODULE_RECONSTRUCTION_TRAINING_TRAINING_PARAMETERS_TEST_SUPPORT_H_
#define TEST_UNIT_CORE_MODULE_RECONSTRUCTION_TRAINING_TRAINING_PARAMETERS_TEST_SUPPORT_H_

#include "wrapped_external/eigen_dense_include.h"

#include "core/module/reconstruction/training/gaussian_training_parameters.h"
#include "test_support/rasterization_test_support.h"

namespace phase::core::module::test_support {

inline GaussianTrainingParameters MakeTrainingParameters(int gaussian_count) {
  GaussianTrainingParameters parameters;
  parameters.gaussians() = geometry::test_support::MakeEmptySet(0);
  for (int index = 0; index < gaussian_count; ++index) {
    geometry::test_support::AppendGaussian(&parameters.gaussians(),
                                           Eigen::Vector3f::Constant(static_cast<float>(index)),
                                           0.1f, 0.5f, Eigen::Vector3f::Constant(0.5f));
  }
  parameters.cameras().push_back(geometry::test_support::MakeCamera(8, 6, 10.0f));
  return parameters;
}

}  // namespace phase::core::module::test_support

#endif  // TEST_UNIT_CORE_MODULE_RECONSTRUCTION_TRAINING_TRAINING_PARAMETERS_TEST_SUPPORT_H_
