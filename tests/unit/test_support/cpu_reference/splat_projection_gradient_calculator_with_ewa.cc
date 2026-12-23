#include "test_support/cpu_reference/splat_projection_gradient_calculator_with_ewa.h"

#include <algorithm>

#include <cmath>

#include "core/geometry/splatting/clamped_ray_slope_calculator.h"
#include "core/geometry/splatting/ewa_projection_calculator.h"
#include "core/geometry/splatting/ewa_projection_jacobian_calculator.h"
#include "core/geometry/splatting/spherical_harmonics_gradient_calculator.h"
#include "core/geometry/transform/opacity_logit_converter.h"
#include "core/geometry/transform/rotation_matrix_calculator.h"

namespace phase::core::geometry {

std::optional<SplatParameterGradient> SplatProjectionGradientCalculatorWithEwa::Run(
    const domain::splat::GaussianSet& gaussians, Eigen::Index index,
    const domain::frame::PinholeCamera& camera, const domain::splat::RenderSettings& settings,
    const domain::splat::ProjectedSplat& splat, const SplatScreenGradient& screen_gradient) {
  SplatParameterGradient gradient;
  gradient.sh_coefficients = Eigen::RowVectorXf::Zero(gaussians.sh_coefficients().cols());
  if (!splat.is_visible()) {
    return gradient;
  }
  const SplatShape shape = CalculateShape(gaussians, index);
  const SplatCameraProjection projection = CalculateProjection(shape, camera);
  const float activated_opacity =
      OpacityLogitConverter::ToOpacity(gaussians.logit_opacities()(index));
  const Eigen::Matrix2f covariance_pixel_gradient = CalculateCovariancePixelGradient(
      splat, screen_gradient, projection.covariance_pixel, activated_opacity);
  const Eigen::Matrix3f covariance_world_gradient =
      projection.jacobian_world.transpose() * covariance_pixel_gradient * projection.jacobian_world;
  const Eigen::Vector3f point_camera_gradient = CalculatePointCameraGradient(
      projection.point_camera, camera, screen_gradient,
      CalculateJacobianGradient(shape, projection, camera, covariance_pixel_gradient));
  gradient.position = camera.rotation_camera_from_world().transpose() * point_camera_gradient;
  const std::optional<SphericalHarmonicsGradient> sh_gradient = CalculateShGradient(
      gaussians, index, camera, settings, shape.mean_world, screen_gradient.color);
  if (!sh_gradient.has_value()) {
    return std::nullopt;
  }
  gradient.sh_coefficients = sh_gradient->coefficients();
  gradient.position += sh_gradient->view_direction();
  gradient.camera_pose =
      CalculateCameraPoseGradient(shape, projection, camera, covariance_pixel_gradient,
                                  point_camera_gradient, sh_gradient->view_direction());
  ApplyShapeGradient(shape, covariance_world_gradient, &gradient);
  gradient.logit_opacity = screen_gradient.opacity * splat.opacity_compensation() *
                           activated_opacity * (1.0f - activated_opacity);
  return gradient;
}

SplatProjectionGradientCalculatorWithEwa::SplatShape
SplatProjectionGradientCalculatorWithEwa::CalculateShape(
    const domain::splat::GaussianSet& gaussians, Eigen::Index index) {
  SplatShape shape;
  shape.mean_world = gaussians.positions().row(index).transpose();
  shape.scale = gaussians.log_scales().row(index).transpose().array().exp().matrix();
  shape.quaternion = gaussians.rotations().row(index).transpose();
  shape.rotation = geometry::RotationMatrixCalculator::Run(shape.quaternion);
  shape.rotation_scale = shape.rotation * shape.scale.asDiagonal();
  shape.covariance_world = shape.rotation_scale * shape.rotation_scale.transpose();
  return shape;
}

SplatProjectionGradientCalculatorWithEwa::SplatCameraProjection
SplatProjectionGradientCalculatorWithEwa::CalculateProjection(
    const SplatShape& shape, const domain::frame::PinholeCamera& camera) {
  const Eigen::Matrix3f& world_to_camera = camera.rotation_camera_from_world();
  SplatCameraProjection projection;
  projection.point_camera =
      world_to_camera * shape.mean_world + camera.translation_camera_from_world();
  projection.jacobian = geometry::EwaProjectionJacobianCalculator::Run(
      projection.point_camera, camera, geometry::EwaProjectionOptions{}.frustum_margin());
  projection.jacobian_world = projection.jacobian * world_to_camera;
  const Eigen::Matrix2f covariance_raw =
      projection.jacobian_world * shape.covariance_world * projection.jacobian_world.transpose();
  projection.covariance_pixel = 0.5f * (covariance_raw + covariance_raw.transpose());
  return projection;
}

Eigen::Matrix2f SplatProjectionGradientCalculatorWithEwa::CalculateCovariancePixelGradient(
    const domain::splat::ProjectedSplat& splat, const SplatScreenGradient& screen_gradient,
    const Eigen::Matrix2f& covariance_pixel, float activated_opacity) {
  Eigen::Matrix2f conic;
  const Eigen::Vector3f& splat_conic = splat.conic();
  conic << splat_conic.x(), splat_conic.y(), splat_conic.y(), splat_conic.z();
  Eigen::Matrix2f conic_gradient;
  conic_gradient << screen_gradient.conic.x(), 0.5f * screen_gradient.conic.y(),
      0.5f * screen_gradient.conic.y(), screen_gradient.conic.z();
  Eigen::Matrix2f covariance_pixel_gradient = -conic * conic_gradient * conic;
  covariance_pixel_gradient +=
      CalculateCompensationGradient(covariance_pixel, screen_gradient.opacity * activated_opacity);
  covariance_pixel_gradient =
      0.5f * (covariance_pixel_gradient + covariance_pixel_gradient.transpose()).eval();
  return covariance_pixel_gradient;
}

Eigen::Matrix<float, 2, 3> SplatProjectionGradientCalculatorWithEwa::CalculateJacobianGradient(
    const SplatShape& shape, const SplatCameraProjection& projection,
    const domain::frame::PinholeCamera& camera, const Eigen::Matrix2f& covariance_pixel_gradient) {
  const Eigen::Matrix<float, 2, 3> jacobian_world_gradient =
      2.0f * covariance_pixel_gradient * projection.jacobian_world * shape.covariance_world;
  return jacobian_world_gradient * camera.rotation_camera_from_world().transpose();
}

Eigen::Vector3f SplatProjectionGradientCalculatorWithEwa::CalculatePointCameraGradient(
    const Eigen::Vector3f& point_camera, const domain::frame::PinholeCamera& camera,
    const SplatScreenGradient& screen_gradient,
    const Eigen::Matrix<float, 2, 3>& jacobian_gradient) {
  const float depth = point_camera.z();
  const float inverse_depth = 1.0f / depth;
  Eigen::Vector3f point_camera_gradient(
      screen_gradient.mean_pixel.x() * camera.fx() * inverse_depth,
      screen_gradient.mean_pixel.y() * camera.fy() * inverse_depth,
      -(screen_gradient.mean_pixel.x() * camera.fx() * point_camera.x() +
        screen_gradient.mean_pixel.y() * camera.fy() * point_camera.y()) *
          inverse_depth * inverse_depth);
  point_camera_gradient +=
      CalculateJacobianPositionGradient(point_camera, camera, jacobian_gradient);
  return point_camera_gradient;
}

std::optional<SphericalHarmonicsGradient>
SplatProjectionGradientCalculatorWithEwa::CalculateShGradient(
    const domain::splat::GaussianSet& gaussians, Eigen::Index index,
    const domain::frame::PinholeCamera& camera, const domain::splat::RenderSettings& settings,
    const Eigen::Vector3f& mean_world, const Eigen::Vector3f& color_gradient) {
  const Eigen::Matrix3f& world_to_camera = camera.rotation_camera_from_world();
  const Eigen::Vector3f camera_center_world =
      -world_to_camera.transpose() * camera.translation_camera_from_world();
  return SphericalHarmonicsGradientCalculator::Run(
      gaussians.sh_coefficients().row(index),
      std::min(gaussians.sh_degree(), settings.max_sh_degree()), mean_world - camera_center_world,
      color_gradient);
}

domain::frame::CameraPoseVector
SplatProjectionGradientCalculatorWithEwa::CalculateCameraPoseGradient(
    const SplatShape& shape, const SplatCameraProjection& projection,
    const domain::frame::PinholeCamera& camera, const Eigen::Matrix2f& covariance_pixel_gradient,
    const Eigen::Vector3f& point_camera_gradient, const Eigen::Vector3f& view_direction_gradient) {
  const Eigen::Vector3f covariance_rotation_gradient =
      CalculateCovarianceRotationGradient(shape, projection, camera, covariance_pixel_gradient);
  domain::frame::CameraPoseVector camera_pose = domain::frame::CameraPoseVector::Zero();
  camera_pose.head<3>() =
      point_camera_gradient + camera.rotation_camera_from_world() * view_direction_gradient;
  camera_pose.tail<3>() =
      projection.point_camera.cross(point_camera_gradient) + covariance_rotation_gradient;
  return camera_pose;
}

Eigen::Vector3f SplatProjectionGradientCalculatorWithEwa::CalculateCovarianceRotationGradient(
    const SplatShape& shape, const SplatCameraProjection& projection,
    const domain::frame::PinholeCamera& camera, const Eigen::Matrix2f& covariance_pixel_gradient) {
  const Eigen::Matrix3f& world_to_camera = camera.rotation_camera_from_world();
  const Eigen::Matrix3f covariance_camera =
      world_to_camera * shape.covariance_world * world_to_camera.transpose();
  const Eigen::Matrix3f covariance_camera_gradient =
      projection.jacobian.transpose() * covariance_pixel_gradient * projection.jacobian;
  const Eigen::Matrix3f covariance_product = covariance_camera * covariance_camera_gradient;
  return Eigen::Vector3f(2.0f * (covariance_product(1, 2) - covariance_product(2, 1)),
                         2.0f * (covariance_product(2, 0) - covariance_product(0, 2)),
                         2.0f * (covariance_product(0, 1) - covariance_product(1, 0)));
}

void SplatProjectionGradientCalculatorWithEwa::ApplyShapeGradient(
    const SplatShape& shape, const Eigen::Matrix3f& covariance_world_gradient,
    SplatParameterGradient* gradient) {
  const Eigen::Matrix3f rotation_scale_gradient =
      2.0f * covariance_world_gradient * shape.rotation_scale;
  const Eigen::Matrix3f rotation_gradient = rotation_scale_gradient * shape.scale.asDiagonal();
  const Eigen::Vector3f scale_gradient =
      (shape.rotation.transpose() * rotation_scale_gradient).diagonal();
  gradient->log_scale = scale_gradient.cwiseProduct(shape.scale);
  gradient->rotation = CalculateQuaternionGradient(shape.quaternion, rotation_gradient);
}

Eigen::Matrix2f SplatProjectionGradientCalculatorWithEwa::CalculateCompensationGradient(
    const Eigen::Matrix2f& covariance_pixel, float compensation_gradient) {
  const Eigen::Matrix2f covariance_dilated =
      covariance_pixel +
      geometry::EwaProjectionCalculator::kDilation2d_ * Eigen::Matrix2f::Identity();
  const float determinant_raw = covariance_pixel.determinant();
  const float determinant_dilated = covariance_dilated.determinant();
  if (!(determinant_raw > 0.0f) || !(determinant_dilated > 0.0f)) {
    return Eigen::Matrix2f::Zero();
  }
  const float compensation = std::sqrt(determinant_raw / determinant_dilated);
  Eigen::Matrix2f raw_cofactor;
  raw_cofactor << covariance_pixel(1, 1), -covariance_pixel(1, 0), -covariance_pixel(0, 1),
      covariance_pixel(0, 0);
  Eigen::Matrix2f dilated_cofactor;
  dilated_cofactor << covariance_dilated(1, 1), -covariance_dilated(1, 0),
      -covariance_dilated(0, 1), covariance_dilated(0, 0);
  const Eigen::Matrix2f ratio_gradient =
      raw_cofactor / determinant_dilated -
      (determinant_raw / (determinant_dilated * determinant_dilated)) * dilated_cofactor;
  return (compensation_gradient * 0.5f / compensation) * ratio_gradient;
}

Eigen::Vector3f SplatProjectionGradientCalculatorWithEwa::CalculateJacobianPositionGradient(
    const Eigen::Vector3f& point_camera, const domain::frame::PinholeCamera& camera,
    const Eigen::Matrix<float, 2, 3>& jacobian_gradient) {
  const float depth = point_camera.z();
  const float inverse_depth = 1.0f / depth;
  const float inverse_depth_squared = inverse_depth * inverse_depth;
  Eigen::Vector3f gradient = Eigen::Vector3f::Zero();
  gradient.z() -= (jacobian_gradient(0, 0) * camera.fx() + jacobian_gradient(1, 1) * camera.fy()) *
                  inverse_depth_squared;

  const float frustum_margin = geometry::EwaProjectionOptions{}.frustum_margin();
  const geometry::ClampedRaySlope slope_x = geometry::ClampedRaySlopeCalculator::Run(
      point_camera.x() * inverse_depth, camera.cx(), camera.fx(), camera.width(), frustum_margin);
  if (slope_x.is_clamped()) {
    gradient.z() += jacobian_gradient(0, 2) * camera.fx() * slope_x.slope() * inverse_depth_squared;
  } else {
    gradient.x() -= jacobian_gradient(0, 2) * camera.fx() * inverse_depth_squared;
    gradient.z() += jacobian_gradient(0, 2) * 2.0f * camera.fx() * point_camera.x() *
                    inverse_depth_squared * inverse_depth;
  }
  const geometry::ClampedRaySlope slope_y = geometry::ClampedRaySlopeCalculator::Run(
      point_camera.y() * inverse_depth, camera.cy(), camera.fy(), camera.height(), frustum_margin);
  if (slope_y.is_clamped()) {
    gradient.z() += jacobian_gradient(1, 2) * camera.fy() * slope_y.slope() * inverse_depth_squared;
  } else {
    gradient.y() -= jacobian_gradient(1, 2) * camera.fy() * inverse_depth_squared;
    gradient.z() += jacobian_gradient(1, 2) * 2.0f * camera.fy() * point_camera.y() *
                    inverse_depth_squared * inverse_depth;
  }
  return gradient;
}

Eigen::Vector4f SplatProjectionGradientCalculatorWithEwa::CalculateQuaternionGradient(
    const Eigen::Vector4f& quaternion, const Eigen::Matrix3f& rotation_gradient) {
  const float squared_norm = quaternion.squaredNorm();
  if (!(squared_norm > kMinimumQuaternionSquaredNorm_) || !std::isfinite(squared_norm)) {
    return Eigen::Vector4f::Zero();
  }
  const float norm = std::sqrt(squared_norm);
  const Eigen::Vector4f unit = quaternion / norm;
  const float w = unit(0);
  const float x = unit(1);
  const float y = unit(2);
  const float z = unit(3);
  const Eigen::Matrix3f& g = rotation_gradient;
  const Eigen::Vector4f unit_gradient(
      2.0f * (-g(0, 1) * z + g(0, 2) * y + g(1, 0) * z - g(1, 2) * x - g(2, 0) * y + g(2, 1) * x),
      2.0f * (g(0, 1) * y + g(0, 2) * z + g(1, 0) * y - 2.0f * g(1, 1) * x - g(1, 2) * w +
              g(2, 0) * z + g(2, 1) * w - 2.0f * g(2, 2) * x),
      2.0f * (-2.0f * g(0, 0) * y + g(0, 1) * x + g(0, 2) * w + g(1, 0) * x + g(1, 2) * z -
              g(2, 0) * w + g(2, 1) * z - 2.0f * g(2, 2) * y),
      2.0f * (-2.0f * g(0, 0) * z - g(0, 1) * w + g(0, 2) * x + g(1, 0) * w - 2.0f * g(1, 1) * z +
              g(1, 2) * y + g(2, 0) * x + g(2, 1) * y));
  return (unit_gradient - unit * unit.dot(unit_gradient)) / norm;
}

}  // namespace phase::core::geometry
