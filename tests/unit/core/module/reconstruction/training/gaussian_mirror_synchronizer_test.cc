#include "core/module/reconstruction/training/gaussian_mirror_synchronizer.h"

#include <gtest/gtest.h>

#include "core/module/reconstruction/training/device_parameter_loader.h"
#include "core/module/reconstruction/training/gaussian_parameter_step_state.h"
#include "core/module/reconstruction/training/gaussian_training_parameters.h"
#include "core/module/reconstruction/training/resident_parameter_binder.h"
#include "parameter_step_test_support.h"

namespace phase::core::module {

TEST(GaussianMirrorSynchronizerTest, AStaleResidentMirrorIsReadOnceAtSync) {
  test_support::UpdaterCalls calls;
  test_support::DeviceUpdatingRasterizer rasterizer(&calls);
  GaussianParameterStepState state = test_support::MakeDeviceStepState(&calls);
  GaussianTrainingParameters parameters = test_support::MakeStepParameters();
  ASSERT_TRUE(DeviceParameterLoader::Run(parameters, &state));
  ResidentParameterBinder::Run(rasterizer, &state);
  EXPECT_FALSE(DeviceParameterLoader::Run(parameters, &state));
  state.set_is_mirror_stale(true);
  EXPECT_EQ(calls.read_parameters_count, 0);
  GaussianMirrorSynchronizer::Run(&state, &parameters.gaussians());
  GaussianMirrorSynchronizer::Run(&state, &parameters.gaussians());
  EXPECT_EQ(calls.read_parameters_count, 1);
}

}  // namespace phase::core::module
