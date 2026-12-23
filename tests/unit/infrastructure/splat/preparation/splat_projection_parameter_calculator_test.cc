#include "infrastructure/splat/preparation/splat_projection_parameter_calculator.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "core/geometry/splatting/gaussian_screen_extent_calculator.h"
#include "infrastructure/splat/splat_test_support.h"

namespace phase::infrastructure::splat {

TEST(SplatProjectionParameterCalculatorTest, TileGridCoversThePartialEdgeTiles) {
  const int tile_size = core::geometry::GaussianScreenExtentCalculator::kDefaultTileSize_;
  const SplatTileGrid grid =
      SplatProjectionParameterCalculator::CalculateTileGrid(2 * tile_size + 1, tile_size);
  EXPECT_EQ(grid.tile_size(), tile_size);
  EXPECT_EQ(grid.tile_count_x(), 3);
  EXPECT_EQ(grid.tile_count_y(), 1);
  EXPECT_EQ(grid.tile_count(), 3u);
}

TEST(SplatProjectionParameterCalculatorTest, ParametersCarryTheCameraAndTheSetup) {
  domain::frame::PinholeCamera camera = test_support::MakeCamera(40, 30, 50.0f);
  camera.translation_camera_from_world() = Eigen::Vector3f(1.0f, 2.0f, 3.0f);
  domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  settings.set_max_sh_degree(1);
  SplatProjectionSetup setup;
  setup.set_gaussian_count(9);
  setup.set_sh_degree(3);
  setup.set_sh_column_count(48);
  setup.set_tile_grid(SplatProjectionParameterCalculator::CalculateTileGrid(40, 30));
  setup.set_is_tile_culling(true);
  setup.set_is_subgroup_per_gaussian(false);
  const VulkanPreprocessingParameters parameters =
      SplatProjectionParameterCalculator::CalculateParameters(camera, settings, setup);
  EXPECT_EQ(parameters.gaussian_count, 9);
  EXPECT_EQ(parameters.sh_degree, 1);
  EXPECT_EQ(parameters.sh_column_count, 48);
  EXPECT_EQ(parameters.image_width, 40);
  EXPECT_EQ(parameters.image_height, 30);
  EXPECT_EQ(parameters.tile_count_x, setup.tile_grid().tile_count_x());
  EXPECT_EQ(parameters.tile_count_y, setup.tile_grid().tile_count_y());
  EXPECT_EQ(parameters.has_smoothing, 0);
  EXPECT_EQ(parameters.fx, 50.0f);
  EXPECT_EQ(parameters.cx, 20.0f);
  EXPECT_EQ(parameters.rotation[0], 1.0f);
  EXPECT_EQ(parameters.rotation[1], 0.0f);
  EXPECT_EQ(parameters.translation[2], 3.0f);
  EXPECT_EQ(parameters.camera_center[0], -1.0f);
  EXPECT_EQ(parameters.camera_center[1], -2.0f);
  EXPECT_EQ(parameters.camera_center[2], -3.0f);
  EXPECT_EQ(parameters.cull_tiles, 1);
  EXPECT_EQ(parameters.min_alpha, settings.min_alpha());
  EXPECT_EQ(parameters.subgroup_per_gaussian, 0);
}

}  // namespace phase::infrastructure::splat
