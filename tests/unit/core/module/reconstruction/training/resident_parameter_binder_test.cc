#include "core/module/reconstruction/training/resident_parameter_binder.h"

#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>

#include "core/module/reconstruction/training/gaussian_parameter_step_state.h"
#include "parameter_step_test_support.h"
#include "test_support/cpu_reference/splat_rasterizer_with_cpu_reference.h"

namespace phase::core::module {

TEST(ResidentParameterBinderTest, BindsTheDeviceParameters) {
  test_support::UpdaterCalls calls;
  test_support::DeviceUpdatingRasterizer rasterizer(&calls);
  GaussianParameterStepState state = test_support::MakeDeviceStepState(&calls);
  EXPECT_NO_THROW(ResidentParameterBinder::Run(rasterizer, &state));
}

TEST(ResidentParameterBinderTest, ARasterizerThatCannotBindTheUpdaterIsAProgrammingError) {
  test_support::UpdaterCalls calls;
  infrastructure::rendering::SplatRasterizerWithCpuReference rasterizer;
  GaussianParameterStepState state = test_support::MakeDeviceStepState(&calls);
  EXPECT_THROW(ResidentParameterBinder::Run(rasterizer, &state), std::logic_error);
}

}  // namespace phase::core::module
