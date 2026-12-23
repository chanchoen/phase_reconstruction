#include "core/module/reconstruction/training/device_parameter_loader.h"

#include <gtest/gtest.h>

#include "core/module/reconstruction/training/gaussian_parameter_step_state.h"
#include "core/module/reconstruction/training/gaussian_training_parameters.h"
#include "parameter_step_test_support.h"

namespace phase::core::module {

TEST(DeviceParameterLoaderTest, LoadsTheParametersIntoTheDeviceOnlyOnce) {
  test_support::UpdaterCalls calls;
  GaussianParameterStepState state = test_support::MakeDeviceStepState(&calls);
  const GaussianTrainingParameters parameters = test_support::MakeStepParameters();
  EXPECT_TRUE(DeviceParameterLoader::Run(parameters, &state));
  EXPECT_TRUE(state.is_device_loaded());
  EXPECT_EQ(calls.load_count, 1);
  EXPECT_FALSE(DeviceParameterLoader::Run(parameters, &state));
  EXPECT_EQ(calls.load_count, 1);
}

}  // namespace phase::core::module
