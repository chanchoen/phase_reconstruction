#include "infrastructure/splat/training/splat_raster_parameter_calculator.h"

#include <gtest/gtest.h>

#include <stdexcept>

#include "domain/splat/render_settings.h"
#include "infrastructure/splat/preparation/vulkan_splat_device_frame.h"

namespace phase::infrastructure::splat {

TEST(SplatRasterParameterCalculatorTest, GroupCountsRoundUpAndAreNeverZero) {
  EXPECT_EQ(SplatRasterParameterCalculator::CalculateGroupCount(0, 16), 1u);
  EXPECT_EQ(SplatRasterParameterCalculator::CalculateGroupCount(16, 16), 1u);
  EXPECT_EQ(SplatRasterParameterCalculator::CalculateGroupCount(17, 16), 2u);
}

TEST(SplatRasterParameterCalculatorTest, BandPixelRowsStopAtTheImageBottom) {
  domain::splat::RenderSettings settings;
  settings.set_image_height(40);
  VulkanSplatDeviceFrame frame;
  frame.set_tile_size(16);
  frame.set_band_row_begin(0);
  frame.set_band_row_end(2);
  EXPECT_EQ(SplatRasterParameterCalculator::CalculateBandPixelRows(frame, settings), 32);
  frame.set_band_row_begin(2);
  frame.set_band_row_end(3);
  EXPECT_EQ(SplatRasterParameterCalculator::CalculateBandPixelRows(frame, settings), 8);
}

TEST(SplatRasterParameterCalculatorTest, CompositingParametersCopyTheSettingsAndTheFrame) {
  domain::splat::RenderSettings settings;
  settings.set_image_width(64);
  settings.set_image_height(48);
  settings.set_background_rgb(Eigen::Vector3f(0.25f, 0.5f, 0.75f));
  VulkanSplatDeviceFrame frame;
  frame.set_splat_count(9);
  frame.set_tile_size(16);
  frame.set_tile_count_x(4);
  const GpuCompositingParameters parameters =
      SplatRasterParameterCalculator::CalculateCompositingParameters(settings, frame);
  EXPECT_EQ(parameters.image_width, 64);
  EXPECT_EQ(parameters.image_height, 48);
  EXPECT_EQ(parameters.splat_count, 9);
  EXPECT_EQ(parameters.tile_size, 16);
  EXPECT_EQ(parameters.tile_count_x, 4);
  EXPECT_EQ(parameters.min_alpha, settings.min_alpha());
  EXPECT_EQ(parameters.max_alpha, settings.max_alpha());
  EXPECT_EQ(parameters.transmittance_epsilon, settings.transmittance_epsilon());
  EXPECT_EQ(parameters.background_red, 0.25f);
  EXPECT_EQ(parameters.background_green, 0.5f);
  EXPECT_EQ(parameters.background_blue, 0.75f);
}

TEST(SplatRasterParameterCalculatorTest, RejectsAFrameOfAnotherSize) {
  domain::splat::RenderSettings settings;
  settings.set_image_width(64);
  settings.set_image_height(48);
  VulkanSplatDeviceFrame frame;
  frame.set_image_width(64);
  frame.set_image_height(48);
  EXPECT_NO_THROW(SplatRasterParameterCalculator::ValidateFrameSize(frame, settings));
  frame.set_image_height(47);
  EXPECT_THROW(SplatRasterParameterCalculator::ValidateFrameSize(frame, settings),
               std::invalid_argument);
}

}  // namespace phase::infrastructure::splat
