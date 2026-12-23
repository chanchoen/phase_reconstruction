#include "core/geometry/structure_from_motion/normalized_keypoint_calculator.h"

#include <gtest/gtest.h>

#include <optional>

namespace phase::core::geometry {

static domain::frame::SparseCamera Camera(domain::frame::SparseCameraModel model,
                                          const std::vector<double>& params) {
  domain::frame::SparseCamera camera;
  camera.set_model(model);
  camera.set_width(640);
  camera.set_height(480);
  camera.set_params(params);
  return camera;
}

TEST(NormalizedKeypointCalculatorTest, RemovesFocalLengthAndPrincipalPoint) {
  Eigen::Matrix<float, Eigen::Dynamic, 2> keypoints(2, 2);
  keypoints << 320.0f, 240.0f, 420.0f, 140.0f;
  const std::optional<Eigen::Matrix<double, Eigen::Dynamic, 2>> normalized =
      NormalizedKeypointCalculator::Run(
          Camera(domain::frame::SparseCameraModel::kPinhole, {500.0, 250.0, 320.0, 240.0}),
          keypoints);

  ASSERT_TRUE(normalized.has_value());
  EXPECT_NEAR((*normalized)(0, 0), 0.0, 1e-12);
  EXPECT_NEAR((*normalized)(1, 0), 0.2, 1e-12);
  EXPECT_NEAR((*normalized)(1, 1), -0.4, 1e-12);
}

TEST(NormalizedKeypointCalculatorTest, InvertsRadialDistortion) {
  const double k = 0.1;
  const Eigen::Vector2d undistorted(0.3, -0.2);
  const Eigen::Vector2d distorted = undistorted * (1.0 + k * undistorted.squaredNorm());
  Eigen::Matrix<float, Eigen::Dynamic, 2> keypoints(1, 2);
  keypoints << static_cast<float>(500.0 * distorted(0) + 320.0),
      static_cast<float>(500.0 * distorted(1) + 240.0);
  const std::optional<Eigen::Matrix<double, Eigen::Dynamic, 2>> normalized =
      NormalizedKeypointCalculator::Run(
          Camera(domain::frame::SparseCameraModel::kSimpleRadial, {500.0, 320.0, 240.0, k}),
          keypoints);

  ASSERT_TRUE(normalized.has_value());
  EXPECT_NEAR((*normalized)(0, 0), undistorted(0), 1e-6);
  EXPECT_NEAR((*normalized)(0, 1), undistorted(1), 1e-6);
}

TEST(NormalizedKeypointCalculatorTest, ReturnsNothingForAnUnsupportedModelOrFocalLength) {
  const Eigen::Matrix<float, Eigen::Dynamic, 2> keypoints =
      Eigen::Matrix<float, Eigen::Dynamic, 2>::Zero(1, 2);
  EXPECT_FALSE(
      NormalizedKeypointCalculator::Run(Camera(domain::frame::SparseCameraModel::kOpencvFisheye,
                                               {500.0, 500.0, 320.0, 240.0, 0.0, 0.0, 0.0, 0.0}),
                                        keypoints)
          .has_value());
  EXPECT_FALSE(
      NormalizedKeypointCalculator::Run(
          Camera(domain::frame::SparseCameraModel::kSimplePinhole, {0.0, 320.0, 240.0}), keypoints)
          .has_value());
}

}  // namespace phase::core::geometry
