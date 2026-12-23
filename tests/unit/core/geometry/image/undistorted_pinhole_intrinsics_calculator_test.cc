#include "core/geometry/image/undistorted_pinhole_intrinsics_calculator.h"

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>
#include <optional>

#include "core/geometry/image/lens_distortion_calculator.h"
#include "distorted_camera_test_support.h"

namespace phase::core::geometry {

static void ExpectSamplesInsideTheSource(const domain::frame::DistortedCamera& source,
                                         const domain::frame::PinholeCamera& output, double u,
                                         double v) {
  const Eigen::Vector2d undistorted((u - output.cx()) / output.fx(),
                                    (v - output.cy()) / output.fy());
  const Eigen::Vector2d distorted = LensDistortionCalculator::Run(source.distortion(), undistorted);
  const double x = source.pinhole().fx() * distorted.x() + source.pinhole().cx();
  const double y = source.pinhole().fy() * distorted.y() + source.pinhole().cy();
  EXPECT_GE(x, 0.5 - 1e-6);
  EXPECT_LE(x, source.pinhole().width() - 0.5 + 1e-6);
  EXPECT_GE(y, 0.5 - 1e-6);
  EXPECT_LE(y, source.pinhole().height() - 0.5 + 1e-6);
}

static void ExpectEveryBorderPixelSamplesInsideTheSource(
    const domain::frame::DistortedCamera& source, const domain::frame::PinholeCamera& output) {
  for (int column = 0; column < output.width(); ++column) {
    ExpectSamplesInsideTheSource(source, output, column + 0.5, 0.5);
    ExpectSamplesInsideTheSource(source, output, column + 0.5, output.height() - 0.5);
  }
  for (int row = 0; row < output.height(); ++row) {
    ExpectSamplesInsideTheSource(source, output, 0.5, row + 0.5);
    ExpectSamplesInsideTheSource(source, output, output.width() - 0.5, row + 0.5);
  }
}

TEST(UndistortedPinholeIntrinsicsCalculator, PinholeKeepsItsIntrinsics) {
  domain::frame::DistortedCamera camera = test_support::SimpleRadial();
  camera.set_distortion(domain::frame::LensDistortion());
  const std::optional<UndistortedPinholeIntrinsics> result =
      UndistortedPinholeIntrinsicsCalculator::Run(camera);
  ASSERT_TRUE(result.has_value());
  EXPECT_NEAR(result->valid_focal_scale(), 1.0, 1e-9);
  EXPECT_NEAR(result->focal_scale(), 1.0, 1e-5);
  EXPECT_NEAR(result->camera().fx(), camera.pinhole().fx(), 1e-3);
  EXPECT_EQ(result->camera().cx(), camera.pinhole().cx());
  EXPECT_NEAR(result->horizontal_fov(), result->source_horizontal_fov(), 1e-6);
}

TEST(UndistortedPinholeIntrinsicsCalculator, PincushionZoomsInJustEnough) {
  const domain::frame::DistortedCamera camera = test_support::ScannetIphoneOpencv();
  const std::optional<UndistortedPinholeIntrinsics> result =
      UndistortedPinholeIntrinsicsCalculator::Run(camera);
  ASSERT_TRUE(result.has_value());
  EXPECT_GT(result->focal_scale(), 1.0);
  EXPECT_LT(result->focal_scale(), 1.05);
  EXPECT_NEAR(result->focal_scale(), result->valid_focal_scale(), 1e-5);
  EXPECT_EQ(result->camera().width(), camera.pinhole().width());
  EXPECT_EQ(result->camera().height(), camera.pinhole().height());
  EXPECT_NEAR(result->camera().fy() / result->camera().fx(),
              camera.pinhole().fy() / camera.pinhole().fx(), 1e-6);
  EXPECT_GT(result->horizontal_fov() / result->source_horizontal_fov(), 0.97);
  ExpectEveryBorderPixelSamplesInsideTheSource(camera, result->camera());
}

TEST(UndistortedPinholeIntrinsicsCalculator, BarrelKeepsItsWholeValidFieldOfView) {
  const domain::frame::DistortedCamera camera = test_support::RationalBarrel();
  const std::optional<UndistortedPinholeIntrinsics> result =
      UndistortedPinholeIntrinsicsCalculator::Run(camera);
  ASSERT_TRUE(result.has_value());
  EXPECT_LT(result->focal_scale(), 1.0);
  EXPECT_GE(result->focal_scale(), UndistortedPinholeIntrinsicsCalculator::kMinFocalScale_);
  EXPECT_NEAR(result->focal_scale(), result->valid_focal_scale(), 1e-5);
  ExpectEveryBorderPixelSamplesInsideTheSource(camera, result->camera());
  domain::frame::PinholeCamera wider = result->camera();
  wider.set_fx(wider.fx() * 0.99f);
  wider.set_fy(wider.fy() * 0.99f);
  const Eigen::Vector2d corner((0.5 - wider.cx()) / wider.fx(), (0.5 - wider.cy()) / wider.fy());
  const Eigen::Vector2d left((0.5 - wider.cx()) / wider.fx(), 0.0);
  const Eigen::Vector2d top(0.0, (0.5 - wider.cy()) / wider.fy());
  bool leaves = false;
  for (const auto& point : {corner, left, top}) {
    const Eigen::Vector2d distorted = LensDistortionCalculator::Run(camera.distortion(), point);
    leaves = leaves || camera.pinhole().fx() * distorted.x() + camera.pinhole().cx() < 0.5 ||
             camera.pinhole().fy() * distorted.y() + camera.pinhole().cy() < 0.5;
  }
  EXPECT_TRUE(leaves);
}

TEST(UndistortedPinholeIntrinsicsCalculator, ScannetFisheyeKeepsItsValidFieldOfView) {
  const domain::frame::DistortedCamera camera = test_support::ScannetDslrFisheye();
  const std::optional<UndistortedPinholeIntrinsics> result =
      UndistortedPinholeIntrinsicsCalculator::Run(camera);
  ASSERT_TRUE(result.has_value());
  EXPECT_GT(result->valid_focal_scale(), UndistortedPinholeIntrinsicsCalculator::kMinFocalScale_);
  EXPECT_NEAR(result->focal_scale(), result->valid_focal_scale(), 1e-5);
  EXPECT_EQ(result->camera().cx(), camera.pinhole().cx());
  EXPECT_EQ(result->camera().cy(), camera.pinhole().cy());
  EXPECT_NEAR(result->camera().fx(), 465.96, 2.0);
  EXPECT_GT(result->source_horizontal_fov(), result->horizontal_fov());
  EXPECT_GT(result->source_horizontal_fov(), 140.0 * std::numbers::pi / 180.0);
  ExpectEveryBorderPixelSamplesInsideTheSource(camera, result->camera());
}

TEST(UndistortedPinholeIntrinsicsCalculator, WiderFisheyeKeepsThreeQuartersOfItsFocalLength) {
  domain::frame::DistortedCamera camera = test_support::ScannetDslrFisheye();
  camera.pinhole().set_height(1752);
  camera.pinhole().set_cy(876.0f);
  const std::optional<UndistortedPinholeIntrinsics> result =
      UndistortedPinholeIntrinsicsCalculator::Run(camera);
  ASSERT_TRUE(result.has_value());
  EXPECT_LT(result->valid_focal_scale(), 0.6);
  EXPECT_EQ(result->focal_scale(), UndistortedPinholeIntrinsicsCalculator::kMinFocalScale_);
  EXPECT_NEAR(result->camera().fx(), 0.75 * camera.pinhole().fx(), 1e-3);
  EXPECT_LT(result->vertical_fov(), result->source_vertical_fov());
  ExpectEveryBorderPixelSamplesInsideTheSource(camera, result->camera());
}

TEST(UndistortedPinholeIntrinsicsCalculator, PrincipalPointOutsideTheImageFails) {
  domain::frame::DistortedCamera camera = test_support::SimpleRadial();
  camera.pinhole().set_cx(-10.0f);
  EXPECT_FALSE(UndistortedPinholeIntrinsicsCalculator::Run(camera).has_value());
  camera = test_support::SimpleRadial();
  camera.pinhole().set_fx(0.0f);
  EXPECT_FALSE(UndistortedPinholeIntrinsicsCalculator::Run(camera).has_value());
}

}  // namespace phase::core::geometry
