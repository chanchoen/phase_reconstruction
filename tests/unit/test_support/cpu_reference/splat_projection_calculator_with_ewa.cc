#include "test_support/cpu_reference/splat_projection_calculator_with_ewa.h"

#include <algorithm>

#include <cmath>

#include "core/geometry/projection/camera_point_projector.h"
#include "core/geometry/splatting/conic_calculator.h"
#include "core/geometry/splatting/ewa_projection_calculator.h"
#include "core/geometry/splatting/gaussian_screen_extent_calculator.h"
#include "core/geometry/splatting/spherical_harmonics_evaluator.h"
#include "core/geometry/transform/covariance_calculator.h"
#include "core/geometry/transform/opacity_logit_converter.h"

namespace phase::core::geometry {

std::vector<domain::splat::ProjectedSplat> SplatProjectionCalculatorWithEwa::Run(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings) {
  const GaussianRows rows{
      gaussians.positions(),
      gaussians.log_scales(),
      gaussians.rotations(),
      gaussians.logit_opacities(),
      gaussians.sh_coefficients(),
      std::min(gaussians.sh_degree(), settings.max_sh_degree()),
      settings.image_width(),
      settings.image_height(),
      -camera.rotation_camera_from_world().transpose() * camera.translation_camera_from_world()};
  const Eigen::Index count = gaussians.size();
  std::vector<domain::splat::ProjectedSplat> projected(static_cast<std::size_t>(count));
  for (Eigen::Index index = 0; index < count; ++index) {
    projected[static_cast<std::size_t>(index)] = ProjectOne(rows, index, camera);
  }
  return projected;
}

domain::splat::ProjectedSplat SplatProjectionCalculatorWithEwa::ProjectOne(
    const GaussianRows& rows, Eigen::Index index, const domain::frame::PinholeCamera& camera) {
  domain::splat::ProjectedSplat splat;
  const Eigen::Vector3f mean_world = rows.positions.row(index).transpose();
  const Eigen::Vector3f log_scale = rows.log_scales.row(index).transpose();
  const Eigen::Vector4f quaternion = rows.rotations.row(index).transpose();
  const float logit_opacity = rows.logit_opacities(index);
  if (!mean_world.allFinite() || !log_scale.allFinite() || !quaternion.allFinite() ||
      !std::isfinite(logit_opacity)) {
    return splat;
  }

  const Eigen::Matrix3f covariance_world =
      geometry::CovarianceCalculator::Run(log_scale, quaternion);
  const geometry::EwaProjection projection =
      geometry::EwaProjectionCalculator::Run(mean_world, covariance_world, camera);
  if (!projection.is_valid()) {
    return splat;
  }
  const geometry::ScreenConic conic = geometry::ConicCalculator::Run(projection.covariance_pixel());
  if (!conic.is_valid()) {
    return splat;
  }
  const domain::splat::GaussianScreenExtent extent = geometry::GaussianScreenExtentCalculator::Run(
      projection.mean_pixel(), conic.radius_pixels(), rows.image_width, rows.image_height);
  if (!extent.is_visible()) {
    return splat;
  }

  const float activated_opacity = OpacityLogitConverter::ToOpacity(logit_opacity);
  splat.set_mean_pixel(projection.mean_pixel());
  splat.set_conic(conic.conic());
  splat.set_opacity_compensation(projection.opacity_compensation());
  splat.set_opacity(activated_opacity * projection.opacity_compensation());
  splat.color() = geometry::SphericalHarmonicsEvaluator::Run(
      rows.sh_coefficients.row(index), rows.sh_degree, mean_world - rows.camera_center_world);
  splat.set_depth(geometry::CameraPointProjector::Run(mean_world, camera).point_camera().z());
  splat.set_extent(extent);
  splat.set_is_visible(splat.color().allFinite() && std::isfinite(splat.opacity()));
  return splat;
}

}  // namespace phase::core::geometry
