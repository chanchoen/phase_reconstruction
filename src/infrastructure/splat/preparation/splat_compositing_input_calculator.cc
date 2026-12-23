#include "infrastructure/splat/preparation/splat_compositing_input_calculator.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/geometry/projection/camera_point_projector.h"
#include "core/geometry/splatting/conic_calculator.h"
#include "core/geometry/splatting/ewa_projection_calculator.h"
#include "core/geometry/splatting/gaussian_screen_extent_calculator.h"
#include "core/geometry/splatting/spherical_harmonics_evaluator.h"
#include "core/geometry/transform/covariance_calculator.h"
#include "core/geometry/transform/opacity_logit_converter.h"
#include "infrastructure/splat/preparation/rasterization_input_validator_with_exception.h"

namespace phase::infrastructure::splat {

SplatCompositingInput SplatCompositingInputCalculator::Run(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings) {
  RasterizationInputValidatorWithException::Run(gaussians, camera, settings);
  const Eigen::Vector3f camera_center_world =
      -camera.rotation_camera_from_world().transpose() * camera.translation_camera_from_world();
  const Eigen::MatrixXf& positions = gaussians.positions();
  const Eigen::MatrixXf& log_scales = gaussians.log_scales();
  const Eigen::MatrixXf& rotations = gaussians.rotations();
  const Eigen::VectorXf& logit_opacities = gaussians.logit_opacities();
  const Eigen::MatrixXf& sh_coefficients = gaussians.sh_coefficients();
  const int sh_degree = gaussians.sh_degree();
  const int image_width = settings.image_width();
  const int image_height = settings.image_height();
  const Eigen::Index gaussian_count = gaussians.size();
  std::vector<DepthKeyedSplat> visible;
  visible.reserve(static_cast<std::size_t>(gaussian_count));
  for (Eigen::Index index = 0; index < gaussian_count; ++index) {
    DepthKeyedSplat projected;
    if (ProjectOne(positions, log_scales, rotations, logit_opacities, sh_coefficients, sh_degree,
                   index, camera, image_width, image_height, camera_center_world, &projected)) {
      visible.push_back(projected);
    }
  }
  std::sort(visible.begin(), visible.end(),
            [](const DepthKeyedSplat& left, const DepthKeyedSplat& right) {
              return left.depth < right.depth ||
                     (left.depth == right.depth && left.gaussian_index < right.gaussian_index);
            });

  SplatCompositingInput input;
  input.sorted_splats.reserve(visible.size());
  input.gaussian_indices.reserve(visible.size());
  input.opacity_compensations.reserve(visible.size());
  for (const auto& projected : visible) {
    input.sorted_splats.push_back(projected.splat);
    input.gaussian_indices.push_back(projected.gaussian_index);
    input.opacity_compensations.push_back(projected.opacity_compensation);
  }
  return input;
}

bool SplatCompositingInputCalculator::ProjectOne(
    const Eigen::MatrixXf& positions, const Eigen::MatrixXf& log_scales,
    const Eigen::MatrixXf& rotations, const Eigen::VectorXf& logit_opacities,
    const Eigen::MatrixXf& sh_coefficients, int sh_degree, Eigen::Index index,
    const domain::frame::PinholeCamera& camera, int image_width, int image_height,
    const Eigen::Vector3f& camera_center_world, DepthKeyedSplat* projected) {
  const Eigen::Vector3f mean_world = positions.row(index).transpose();
  const Eigen::Vector3f log_scale = log_scales.row(index).transpose();
  const Eigen::Vector4f quaternion = rotations.row(index).transpose();
  const float logit_opacity = logit_opacities(index);
  if (!mean_world.allFinite() || !log_scale.allFinite() || !quaternion.allFinite() ||
      !std::isfinite(logit_opacity)) {
    return false;
  }

  const Eigen::Matrix3f covariance_world =
      core::geometry::CovarianceCalculator::Run(log_scale, quaternion);
  const core::geometry::EwaProjection projection =
      core::geometry::EwaProjectionCalculator::Run(mean_world, covariance_world, camera);
  if (!projection.is_valid()) {
    return false;
  }
  const core::geometry::ScreenConic conic =
      core::geometry::ConicCalculator::Run(projection.covariance_pixel());
  if (!conic.is_valid()) {
    return false;
  }
  const Eigen::Vector2f& mean_pixel = projection.mean_pixel();
  const domain::splat::GaussianScreenExtent extent =
      core::geometry::GaussianScreenExtentCalculator::Run(mean_pixel, conic.radius_pixels(),
                                                          image_width, image_height);
  if (!extent.is_visible()) {
    return false;
  }

  const float activated_opacity = core::geometry::OpacityLogitConverter::ToOpacity(logit_opacity);
  const float opacity_compensation = projection.opacity_compensation();
  const float opacity = activated_opacity * opacity_compensation;
  const Eigen::Vector3f color = core::geometry::SphericalHarmonicsEvaluator::Run(
      sh_coefficients.row(index), sh_degree, mean_world - camera_center_world);
  if (!color.allFinite() || !std::isfinite(opacity)) {
    return false;
  }

  projected->depth =
      core::geometry::CameraPointProjector::Run(mean_world, camera).point_camera().z();
  projected->gaussian_index = static_cast<int>(index);
  projected->opacity_compensation = opacity_compensation;
  GpuSplat& splat = projected->splat;
  const Eigen::Vector3f& conic_values = conic.conic();
  splat.mean_x = mean_pixel.x();
  splat.mean_y = mean_pixel.y();
  splat.conic_a = conic_values.x();
  splat.conic_b = conic_values.y();
  splat.conic_c = conic_values.z();
  splat.opacity = opacity;
  splat.color_red = color.x();
  splat.color_green = color.y();
  splat.color_blue = color.z();
  splat.pixel_min_x = extent.pixel_min().x();
  splat.pixel_min_y = extent.pixel_min().y();
  splat.pixel_max_x = extent.pixel_max().x();
  splat.pixel_max_y = extent.pixel_max().y();
  splat.tile_min_x = extent.tile_min().x();
  splat.tile_min_y = extent.tile_min().y();
  splat.tile_max_x = extent.tile_max().x();
  splat.tile_max_y = extent.tile_max().y();
  return true;
}

}  // namespace phase::infrastructure::splat
