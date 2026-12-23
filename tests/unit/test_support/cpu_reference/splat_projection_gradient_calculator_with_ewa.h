#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_PROJECTION_GRADIENT_CALCULATOR_WITH_EWA_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_PROJECTION_GRADIENT_CALCULATOR_WITH_EWA_H_

#include <optional>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/splatting/spherical_harmonics_gradient_calculator.h"
#include "domain/frame/camera_pose_vector.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/projected_splat.h"
#include "domain/splat/render_settings.h"

namespace phase::core::geometry {

struct SplatScreenGradient {
  Eigen::Vector2f mean_pixel = Eigen::Vector2f::Zero();
  Eigen::Vector3f conic = Eigen::Vector3f::Zero();
  float opacity = 0.0f;
  Eigen::Vector3f color = Eigen::Vector3f::Zero();
};

struct SplatParameterGradient {
  Eigen::Vector3f position = Eigen::Vector3f::Zero();
  Eigen::Vector3f log_scale = Eigen::Vector3f::Zero();
  Eigen::Vector4f rotation = Eigen::Vector4f::Zero();
  float logit_opacity = 0.0f;
  Eigen::RowVectorXf sh_coefficients;
  domain::frame::CameraPoseVector camera_pose = domain::frame::CameraPoseVector::Zero();
};

class SplatProjectionGradientCalculatorWithEwa {
 public:
  static std::optional<SplatParameterGradient> Run(const domain::splat::GaussianSet& gaussians,
                                                   Eigen::Index index,
                                                   const domain::frame::PinholeCamera& camera,
                                                   const domain::splat::RenderSettings& settings,
                                                   const domain::splat::ProjectedSplat& splat,
                                                   const SplatScreenGradient& screen_gradient);

 private:
  struct SplatShape {
    Eigen::Vector3f mean_world = Eigen::Vector3f::Zero();
    Eigen::Vector3f scale = Eigen::Vector3f::Zero();
    Eigen::Vector4f quaternion = Eigen::Vector4f::Zero();
    Eigen::Matrix3f rotation = Eigen::Matrix3f::Zero();
    Eigen::Matrix3f rotation_scale = Eigen::Matrix3f::Zero();
    Eigen::Matrix3f covariance_world = Eigen::Matrix3f::Zero();
  };

  struct SplatCameraProjection {
    Eigen::Vector3f point_camera = Eigen::Vector3f::Zero();
    Eigen::Matrix<float, 2, 3> jacobian = Eigen::Matrix<float, 2, 3>::Zero();
    Eigen::Matrix<float, 2, 3> jacobian_world = Eigen::Matrix<float, 2, 3>::Zero();
    Eigen::Matrix2f covariance_pixel = Eigen::Matrix2f::Zero();
  };

  static constexpr float kMinimumQuaternionSquaredNorm_ = 1e-20f;

  static SplatShape CalculateShape(const domain::splat::GaussianSet& gaussians, Eigen::Index index);
  static SplatCameraProjection CalculateProjection(const SplatShape& shape,
                                                   const domain::frame::PinholeCamera& camera);
  static Eigen::Matrix2f CalculateCovariancePixelGradient(
      const domain::splat::ProjectedSplat& splat, const SplatScreenGradient& screen_gradient,
      const Eigen::Matrix2f& covariance_pixel, float activated_opacity);
  static Eigen::Matrix<float, 2, 3> CalculateJacobianGradient(
      const SplatShape& shape, const SplatCameraProjection& projection,
      const domain::frame::PinholeCamera& camera, const Eigen::Matrix2f& covariance_pixel_gradient);
  static Eigen::Vector3f CalculatePointCameraGradient(
      const Eigen::Vector3f& point_camera, const domain::frame::PinholeCamera& camera,
      const SplatScreenGradient& screen_gradient,
      const Eigen::Matrix<float, 2, 3>& jacobian_gradient);
  static std::optional<SphericalHarmonicsGradient> CalculateShGradient(
      const domain::splat::GaussianSet& gaussians, Eigen::Index index,
      const domain::frame::PinholeCamera& camera, const domain::splat::RenderSettings& settings,
      const Eigen::Vector3f& mean_world, const Eigen::Vector3f& color_gradient);
  static domain::frame::CameraPoseVector CalculateCameraPoseGradient(
      const SplatShape& shape, const SplatCameraProjection& projection,
      const domain::frame::PinholeCamera& camera, const Eigen::Matrix2f& covariance_pixel_gradient,
      const Eigen::Vector3f& point_camera_gradient, const Eigen::Vector3f& view_direction_gradient);
  static Eigen::Vector3f CalculateCovarianceRotationGradient(
      const SplatShape& shape, const SplatCameraProjection& projection,
      const domain::frame::PinholeCamera& camera, const Eigen::Matrix2f& covariance_pixel_gradient);
  static void ApplyShapeGradient(const SplatShape& shape,
                                 const Eigen::Matrix3f& covariance_world_gradient,
                                 SplatParameterGradient* gradient);

  static Eigen::Matrix2f CalculateCompensationGradient(const Eigen::Matrix2f& covariance_pixel,
                                                       float compensation_gradient);

  static Eigen::Vector3f CalculateJacobianPositionGradient(
      const Eigen::Vector3f& point_camera, const domain::frame::PinholeCamera& camera,
      const Eigen::Matrix<float, 2, 3>& jacobian_gradient);

  static Eigen::Vector4f CalculateQuaternionGradient(const Eigen::Vector4f& quaternion,
                                                     const Eigen::Matrix3f& rotation_gradient);
};

}  // namespace phase::core::geometry

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_PROJECTION_GRADIENT_CALCULATOR_WITH_EWA_H_
