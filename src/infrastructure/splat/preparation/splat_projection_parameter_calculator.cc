#include "infrastructure/splat/preparation/splat_projection_parameter_calculator.h"

#include <algorithm>

#include "core/geometry/splatting/ewa_projection_calculator.h"
#include "core/geometry/splatting/gaussian_screen_extent_calculator.h"

namespace phase::infrastructure::splat {

SplatTileGrid SplatProjectionParameterCalculator::CalculateTileGrid(int image_width,
                                                                    int image_height) {
  SplatTileGrid grid;
  grid.set_tile_size(core::geometry::GaussianScreenExtentCalculator::kDefaultTileSize_);
  grid.set_tile_count_x((image_width + grid.tile_size() - 1) / grid.tile_size());
  grid.set_tile_count_y((image_height + grid.tile_size() - 1) / grid.tile_size());
  grid.set_tile_count(static_cast<std::size_t>(grid.tile_count_x()) *
                      static_cast<std::size_t>(grid.tile_count_y()));
  return grid;
}

VulkanPreprocessingParameters SplatProjectionParameterCalculator::CalculateParameters(
    const domain::frame::PinholeCamera& camera, const domain::splat::RenderSettings& settings,
    const SplatProjectionSetup& setup) {
  VulkanPreprocessingParameters parameters{};
  parameters.gaussian_count = setup.gaussian_count();
  parameters.projected_count = setup.gaussian_count();
  parameters.sh_degree = std::min(setup.sh_degree(), settings.max_sh_degree());
  parameters.sh_column_count = setup.sh_column_count();
  parameters.image_width = settings.image_width();
  parameters.image_height = settings.image_height();
  parameters.tile_size = setup.tile_grid().tile_size();
  parameters.tile_count_x = setup.tile_grid().tile_count_x();
  parameters.tile_count_y = setup.tile_grid().tile_count_y();
  parameters.fx = camera.fx();
  parameters.fy = camera.fy();
  parameters.cx = camera.cx();
  parameters.cy = camera.cy();
  ApplyCameraPose(camera, &parameters);
  const core::geometry::EwaProjectionOptions ewa_options;
  parameters.near_depth = ewa_options.near_depth();
  parameters.frustum_margin = ewa_options.frustum_margin();
  parameters.dilation = core::geometry::EwaProjectionCalculator::kDilation2d_;
  parameters.cull_tiles = setup.is_tile_culling() ? 1 : 0;
  parameters.min_alpha = settings.min_alpha();
  parameters.subgroup_per_gaussian = setup.is_subgroup_per_gaussian() ? 1 : 0;
  return parameters;
}

void SplatProjectionParameterCalculator::ApplyCameraPose(
    const domain::frame::PinholeCamera& camera, VulkanPreprocessingParameters* parameters) {
  const Eigen::Matrix3f& rotation = camera.rotation_camera_from_world();
  const Eigen::Vector3f& translation = camera.translation_camera_from_world();
  for (int row = 0; row < 3; ++row) {
    for (int column = 0; column < 3; ++column) {
      parameters->rotation[row * 3 + column] = rotation(row, column);
    }
    parameters->translation[row] = translation(row);
  }
  const Eigen::Vector3f camera_center_world = -rotation.transpose() * translation;
  for (int axis = 0; axis < 3; ++axis) {
    parameters->camera_center[axis] = camera_center_world(axis);
  }
}

std::size_t SplatProjectionCounts::visible_count() const {
  return visible_count_;
}

void SplatProjectionCounts::set_visible_count(std::size_t visible_count) {
  visible_count_ = visible_count;
}

std::size_t SplatProjectionCounts::entry_count() const {
  return entry_count_;
}

void SplatProjectionCounts::set_entry_count(std::size_t entry_count) {
  entry_count_ = entry_count;
}

int SplatProjectionSetup::gaussian_count() const {
  return gaussian_count_;
}

void SplatProjectionSetup::set_gaussian_count(int gaussian_count) {
  gaussian_count_ = gaussian_count;
}

int SplatProjectionSetup::sh_degree() const {
  return sh_degree_;
}

void SplatProjectionSetup::set_sh_degree(int sh_degree) {
  sh_degree_ = sh_degree;
}

int SplatProjectionSetup::sh_column_count() const {
  return sh_column_count_;
}

void SplatProjectionSetup::set_sh_column_count(int sh_column_count) {
  sh_column_count_ = sh_column_count;
}

const SplatTileGrid& SplatProjectionSetup::tile_grid() const {
  return tile_grid_;
}

SplatTileGrid& SplatProjectionSetup::tile_grid() {
  return tile_grid_;
}

void SplatProjectionSetup::set_tile_grid(const SplatTileGrid& tile_grid) {
  tile_grid_ = tile_grid;
}

bool SplatProjectionSetup::is_tile_culling() const {
  return is_tile_culling_;
}

void SplatProjectionSetup::set_is_tile_culling(bool is_tile_culling) {
  is_tile_culling_ = is_tile_culling;
}

bool SplatProjectionSetup::is_subgroup_per_gaussian() const {
  return is_subgroup_per_gaussian_;
}

void SplatProjectionSetup::set_is_subgroup_per_gaussian(bool is_subgroup_per_gaussian) {
  is_subgroup_per_gaussian_ = is_subgroup_per_gaussian;
}

int SplatTileGrid::tile_size() const {
  return tile_size_;
}

void SplatTileGrid::set_tile_size(int tile_size) {
  tile_size_ = tile_size;
}

int SplatTileGrid::tile_count_x() const {
  return tile_count_x_;
}

void SplatTileGrid::set_tile_count_x(int tile_count_x) {
  tile_count_x_ = tile_count_x;
}

int SplatTileGrid::tile_count_y() const {
  return tile_count_y_;
}

void SplatTileGrid::set_tile_count_y(int tile_count_y) {
  tile_count_y_ = tile_count_y;
}

std::size_t SplatTileGrid::tile_count() const {
  return tile_count_;
}

void SplatTileGrid::set_tile_count(std::size_t tile_count) {
  tile_count_ = tile_count;
}

}  // namespace phase::infrastructure::splat
