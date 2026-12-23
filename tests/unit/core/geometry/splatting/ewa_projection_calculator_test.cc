#include "core/geometry/splatting/ewa_projection_calculator.h"

#include <gtest/gtest.h>
#include <cmath>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/pinhole_camera.h"

namespace phase::core::geometry {

struct EwaProjectionCalculatorTest {
  static constexpr float kFocalLength_ = 500.0f;
  static constexpr int kWidth_ = 640;
  static constexpr int kHeight_ = 480;
};

static domain::frame::PinholeCamera MakeAxisAlignedCamera() {
  domain::frame::PinholeCamera camera;
  camera.set_width(EwaProjectionCalculatorTest::kWidth_);
  camera.set_height(EwaProjectionCalculatorTest::kHeight_);
  camera.set_fx(EwaProjectionCalculatorTest::kFocalLength_);
  camera.set_fy(EwaProjectionCalculatorTest::kFocalLength_);
  camera.set_cx(0.5f * EwaProjectionCalculatorTest::kWidth_);
  camera.set_cy(0.5f * EwaProjectionCalculatorTest::kHeight_);
  return camera;
}

static domain::frame::PinholeCamera MakeCameraLookingAlongWorldX() {
  domain::frame::PinholeCamera camera = MakeAxisAlignedCamera();
  camera.rotation_camera_from_world() << 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, -1.0f, 1.0f, 0.0f, 0.0f;
  return camera;
}

static Eigen::Matrix2f IsotropicFootprint(float sigma, float depth, float slope_x, float slope_y) {
  const float scale = sigma * EwaProjectionCalculatorTest::kFocalLength_ / depth;
  Eigen::Matrix2f footprint;
  footprint << 1.0f + slope_x * slope_x, slope_x * slope_y, slope_x * slope_y,
      1.0f + slope_y * slope_y;
  return scale * scale * footprint;
}

TEST(EwaProjectionCalculator, IsotropicGaussianOnAxisMatchesAnalyticFootprint) {
  const domain::frame::PinholeCamera camera = MakeAxisAlignedCamera();
  for (const auto& depth : {0.5f, 2.0f, 10.0f}) {
    for (const auto& sigma : {0.01f, 0.1f}) {
      const EwaProjection projection = EwaProjectionCalculator::Run(
          Eigen::Vector3f(0.0f, 0.0f, depth), sigma * sigma * Eigen::Matrix3f::Identity(), camera);
      ASSERT_TRUE(projection.is_valid());
      const float expected_variance =
          std::pow(EwaProjectionCalculatorTest::kFocalLength_ * sigma / depth, 2.0f);
      const Eigen::Matrix2f expected =
          (expected_variance + EwaProjectionCalculator::kDilation2d_) * Eigen::Matrix2f::Identity();
      EXPECT_TRUE(projection.covariance_pixel().isApprox(expected, 1e-5f));
      EXPECT_NEAR(projection.mean_pixel().x(), camera.cx(), 1e-4f);
      EXPECT_NEAR(projection.mean_pixel().y(), camera.cy(), 1e-4f);
      EXPECT_NEAR(projection.opacity_compensation(),
                  expected_variance / (expected_variance + EwaProjectionCalculator::kDilation2d_),
                  1e-5f);
    }
  }
}

TEST(EwaProjectionCalculator, IsotropicGaussianOffAxisMatchesAnalyticFootprint) {
  const domain::frame::PinholeCamera camera = MakeAxisAlignedCamera();
  const Eigen::Vector3f mean_camera(0.6f, -0.4f, 2.0f);
  const float sigma = 0.05f;
  const EwaProjection projection = EwaProjectionCalculator::Run(
      mean_camera, sigma * sigma * Eigen::Matrix3f::Identity(), camera);
  ASSERT_TRUE(projection.is_valid());
  const Eigen::Matrix2f expected =
      IsotropicFootprint(sigma, 2.0f, 0.3f, -0.2f) +
      EwaProjectionCalculator::kDilation2d_ * Eigen::Matrix2f::Identity();
  EXPECT_TRUE(projection.covariance_pixel().isApprox(expected, 1e-5f));
  EXPECT_NEAR(projection.mean_pixel().x(),
              camera.cx() + EwaProjectionCalculatorTest::kFocalLength_ * 0.3f, 1e-3f);
  EXPECT_NEAR(projection.mean_pixel().y(),
              camera.cy() - EwaProjectionCalculatorTest::kFocalLength_ * 0.2f, 1e-3f);
}

TEST(EwaProjectionCalculator, JacobianSlopeIsClampedOutsideFrustumMargin) {
  const domain::frame::PinholeCamera camera = MakeAxisAlignedCamera();
  const float sigma = 0.05f;
  const float depth = 1.0f;
  const float slope_x = 5.0f;
  const EwaProjection projection =
      EwaProjectionCalculator::Run(Eigen::Vector3f(slope_x * depth, 0.0f, depth),
                                   sigma * sigma * Eigen::Matrix3f::Identity(), camera);
  ASSERT_TRUE(projection.is_valid());

  const float tan_half_fov_x =
      0.5f * EwaProjectionCalculatorTest::kWidth_ / EwaProjectionCalculatorTest::kFocalLength_;
  const float clamped_slope = 1.3f * tan_half_fov_x;
  const Eigen::Matrix2f expected =
      IsotropicFootprint(sigma, depth, clamped_slope, 0.0f) +
      EwaProjectionCalculator::kDilation2d_ * Eigen::Matrix2f::Identity();
  EXPECT_TRUE(projection.covariance_pixel().isApprox(expected, 1e-5f));
  EXPECT_NEAR(projection.mean_pixel().x(),
              camera.cx() + EwaProjectionCalculatorTest::kFocalLength_ * slope_x, 1e-2f);
}

TEST(EwaProjectionCalculator, JacobianSlopeClampUsesPrincipalPointPerSide) {
  domain::frame::PinholeCamera camera = MakeAxisAlignedCamera();
  camera.set_cx(100.0f);
  const float sigma = 0.05f;
  const float depth = 1.0f;
  const float slack = 0.3f * 0.5f * EwaProjectionCalculatorTest::kWidth_ /
                      EwaProjectionCalculatorTest::kFocalLength_;
  const float limit_negative = camera.cx() / EwaProjectionCalculatorTest::kFocalLength_ + slack;
  const float limit_positive = (EwaProjectionCalculatorTest::kWidth_ - camera.cx()) /
                                   EwaProjectionCalculatorTest::kFocalLength_ +
                               slack;

  const EwaProjection left = EwaProjectionCalculator::Run(
      Eigen::Vector3f(-4.0f, 0.0f, depth), sigma * sigma * Eigen::Matrix3f::Identity(), camera);
  ASSERT_TRUE(left.is_valid());
  EXPECT_NEAR(left.covariance_pixel()(0, 0) - EwaProjectionCalculator::kDilation2d_,
              IsotropicFootprint(sigma, depth, limit_negative, 0.0f)(0, 0), 1e-2f);

  const EwaProjection right = EwaProjectionCalculator::Run(
      Eigen::Vector3f(4.0f, 0.0f, depth), sigma * sigma * Eigen::Matrix3f::Identity(), camera);
  ASSERT_TRUE(right.is_valid());
  EXPECT_NEAR(right.covariance_pixel()(0, 0) - EwaProjectionCalculator::kDilation2d_,
              IsotropicFootprint(sigma, depth, limit_positive, 0.0f)(0, 0), 1e-2f);
}

TEST(EwaProjectionCalculator, WorldToCameraRotationIsApplied) {
  const domain::frame::PinholeCamera camera = MakeCameraLookingAlongWorldX();
  const float depth = 4.0f;
  const Eigen::Vector3f standard_deviations(0.3f, 0.2f, 0.05f);
  const Eigen::Matrix3f covariance_world =
      Eigen::Vector3f(standard_deviations.array().square()).asDiagonal();
  const EwaProjection projection =
      EwaProjectionCalculator::Run(Eigen::Vector3f(depth, 0.0f, 0.0f), covariance_world, camera);
  ASSERT_TRUE(projection.is_valid());
  const float scale = EwaProjectionCalculatorTest::kFocalLength_ / depth;
  Eigen::Matrix2f expected;
  expected << std::pow(scale * standard_deviations.y(), 2.0f), 0.0f, 0.0f,
      std::pow(scale * standard_deviations.z(), 2.0f);
  expected += EwaProjectionCalculator::kDilation2d_ * Eigen::Matrix2f::Identity();
  EXPECT_TRUE(projection.covariance_pixel().isApprox(expected, 1e-5f));
  EXPECT_NEAR(projection.mean_pixel().x(), camera.cx(), 1e-4f);
  EXPECT_NEAR(projection.mean_pixel().y(), camera.cy(), 1e-4f);
}

TEST(EwaProjectionCalculator, DilationGrowsTheDeterminant) {
  const domain::frame::PinholeCamera camera = MakeAxisAlignedCamera();
  const float sigma = 0.004f;
  const float depth = 2.0f;
  const EwaProjection projection = EwaProjectionCalculator::Run(
      Eigen::Vector3f(0.0f, 0.0f, depth), sigma * sigma * Eigen::Matrix3f::Identity(), camera);
  ASSERT_TRUE(projection.is_valid());
  const float raw_variance =
      std::pow(EwaProjectionCalculatorTest::kFocalLength_ * sigma / depth, 2.0f);
  EXPECT_NEAR(projection.covariance_pixel().determinant(),
              std::pow(raw_variance + EwaProjectionCalculator::kDilation2d_, 2.0f), 1e-5f);
  EXPECT_GT(projection.covariance_pixel().determinant(), raw_variance * raw_variance);
}

TEST(EwaProjectionCalculator, MipCompensationMatchesDeterminantRatio) {
  const domain::frame::PinholeCamera camera = MakeAxisAlignedCamera();
  const float depth = 2.0f;
  for (const auto& sigma : {0.0005f, 0.004f, 0.02f, 0.5f}) {
    const EwaProjection mip = EwaProjectionCalculator::Run(
        Eigen::Vector3f(0.0f, 0.0f, depth), sigma * sigma * Eigen::Matrix3f::Identity(), camera);
    ASSERT_TRUE(mip.is_valid());

    const float raw_variance =
        std::pow(EwaProjectionCalculatorTest::kFocalLength_ * sigma / depth, 2.0f);
    const float expected = raw_variance / (raw_variance + EwaProjectionCalculator::kDilation2d_);
    EXPECT_NEAR(mip.opacity_compensation(), expected, 1e-4f);
    EXPECT_GT(mip.opacity_compensation(), 0.0f);
    EXPECT_LE(mip.opacity_compensation(), 1.0f);
  }
}

TEST(EwaProjectionCalculator, MipCompensationApproachesOneForLargeSplats) {
  const domain::frame::PinholeCamera camera = MakeAxisAlignedCamera();
  const EwaProjection projection = EwaProjectionCalculator::Run(
      Eigen::Vector3f(0.0f, 0.0f, 2.0f), 0.25f * Eigen::Matrix3f::Identity(), camera);
  ASSERT_TRUE(projection.is_valid());
  EXPECT_GT(projection.opacity_compensation(), 0.999f);
  EXPECT_LE(projection.opacity_compensation(), 1.0f);
}

TEST(EwaProjectionCalculator, MipCompensationShrinksAsSplatsShrink) {
  const domain::frame::PinholeCamera camera = MakeAxisAlignedCamera();
  float previous = 1.0f;
  for (const auto& sigma : {0.1f, 0.01f, 0.001f, 0.0001f}) {
    const EwaProjection projection = EwaProjectionCalculator::Run(
        Eigen::Vector3f(0.0f, 0.0f, 2.0f), sigma * sigma * Eigen::Matrix3f::Identity(), camera);
    ASSERT_TRUE(projection.is_valid());
    EXPECT_LT(projection.opacity_compensation(), previous);
    previous = projection.opacity_compensation();
  }
}

TEST(EwaProjectionCalculator, DegenerateFlatGaussianStaysValidWithZeroMipCompensation) {
  const domain::frame::PinholeCamera camera = MakeAxisAlignedCamera();
  Eigen::Matrix3f covariance = Eigen::Matrix3f::Zero();
  covariance(0, 0) = 0.01f;
  const EwaProjection projection =
      EwaProjectionCalculator::Run(Eigen::Vector3f(0.0f, 0.0f, 2.0f), covariance, camera);
  ASSERT_TRUE(projection.is_valid());
  EXPECT_NEAR(projection.opacity_compensation(), 0.0f, 1e-3f);
  EXPECT_GT(projection.covariance_pixel().determinant(), 0.0f);
}

TEST(EwaProjectionCalculator, RejectsGaussiansAtOrBehindNearDepth) {
  const domain::frame::PinholeCamera camera = MakeAxisAlignedCamera();
  const Eigen::Matrix3f covariance = 0.01f * Eigen::Matrix3f::Identity();
  EXPECT_FALSE(EwaProjectionCalculator::Run(Eigen::Vector3f(0.0f, 0.0f, -1.0f), covariance, camera)
                   .is_valid());
  EXPECT_FALSE(EwaProjectionCalculator::Run(Eigen::Vector3f(0.0f, 0.0f, 0.0f), covariance, camera)
                   .is_valid());
  EXPECT_FALSE(EwaProjectionCalculator::Run(Eigen::Vector3f(0.0f, 0.0f, 0.005f), covariance, camera)
                   .is_valid());
  EXPECT_TRUE(EwaProjectionCalculator::Run(Eigen::Vector3f(0.0f, 0.0f, 0.02f), covariance, camera)
                  .is_valid());

  EwaProjectionOptions far_near_plane;
  far_near_plane.set_near_depth(1.0f);
  EXPECT_FALSE(EwaProjectionCalculator::Run(Eigen::Vector3f(0.0f, 0.0f, 0.5f), covariance, camera,
                                            far_near_plane)
                   .is_valid());
}

TEST(EwaProjectionCalculator, RejectsInvalidCameraAndNonFiniteInput) {
  domain::frame::PinholeCamera camera = MakeAxisAlignedCamera();
  const Eigen::Matrix3f covariance = 0.01f * Eigen::Matrix3f::Identity();
  Eigen::Matrix3f non_finite = covariance;
  non_finite(1, 1) = std::nanf("");
  EXPECT_FALSE(EwaProjectionCalculator::Run(Eigen::Vector3f(0.0f, 0.0f, 2.0f), non_finite, camera)
                   .is_valid());

  camera.set_fx(0.0f);
  EXPECT_FALSE(EwaProjectionCalculator::Run(Eigen::Vector3f(0.0f, 0.0f, 2.0f), covariance, camera)
                   .is_valid());
}

}  // namespace phase::core::geometry
