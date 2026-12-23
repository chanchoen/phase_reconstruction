#include "core/geometry/image/lens_undistortion_calculator_with_newton.h"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include "core/geometry/image/lens_distortion_calculator.h"
#include "core/geometry/image/undistorted_pinhole_intrinsics_calculator.h"
#include "distorted_camera_test_support.h"

namespace phase::core::geometry {

struct NamedCamera {
  std::string name;
  domain::frame::DistortedCamera camera;
};

static std::vector<NamedCamera> Cameras() {
  return {{"SIMPLE_RADIAL", test_support::SimpleRadial()},
          {"OPENCV (ScanNet++ iPhone)", test_support::ScannetIphoneOpencv()},
          {"FULL_OPENCV rational", test_support::RationalBarrel()},
          {"OPENCV_FISHEYE (ScanNet++ DSLR)", test_support::ScannetDslrFisheye()}};
}

TEST(LensUndistortionCalculatorWithNewton, RoundTripRecoversTheRayForEveryModel) {
  for (const auto& named : Cameras()) {
    const std::optional<UndistortedPinholeIntrinsics> intrinsics =
        UndistortedPinholeIntrinsicsCalculator::Run(named.camera);
    ASSERT_TRUE(intrinsics.has_value()) << named.name;
    const domain::frame::PinholeCamera& output = intrinsics->camera();
    double worst_pixel_error = 0.0;
    for (int row = 0; row <= 32; ++row) {
      for (int column = 0; column <= 32; ++column) {
        const double u = output.width() * column / 32.0;
        const double v = output.height() * row / 32.0;
        const Eigen::Vector2d undistorted((u - output.cx()) / output.fx(),
                                          (v - output.cy()) / output.fy());
        const Eigen::Vector2d distorted =
            LensDistortionCalculator::Run(named.camera.distortion(), undistorted);
        const std::optional<Eigen::Vector2d> recovered =
            LensUndistortionCalculatorWithNewton::Run(named.camera.distortion(), distorted);
        ASSERT_TRUE(recovered.has_value()) << named.name << " at " << u << ", " << v;
        const double error = (*recovered - undistorted).norm();
        EXPECT_LE(error, 1e-9 * (1.0 + undistorted.norm())) << named.name;
        worst_pixel_error = std::max(worst_pixel_error, error * output.fx());
      }
    }
    EXPECT_LT(worst_pixel_error, 1e-6) << named.name;
  }
}

TEST(LensUndistortionCalculatorWithNewton, UnprojectionInvertsTheSourceImage) {
  for (const auto& named : Cameras()) {
    const domain::frame::PinholeCamera& source = named.camera.pinhole();
    int recovered_count = 0;
    for (int row = 0; row <= 24; ++row) {
      for (int column = 0; column <= 24; ++column) {
        const Eigen::Vector2d distorted(
            (source.width() * column / 24.0 - source.cx()) / source.fx(),
            (source.height() * row / 24.0 - source.cy()) / source.fy());
        const std::optional<Eigen::Vector2d> undistorted =
            LensUndistortionCalculatorWithNewton::Run(named.camera.distortion(), distorted);
        if (!undistorted.has_value()) {
          continue;
        }
        ++recovered_count;
        const Eigen::Vector2d again =
            LensDistortionCalculator::Run(named.camera.distortion(), *undistorted);
        EXPECT_LT((again - distorted).norm() * source.fx(), 1e-6) << named.name;
      }
    }
    EXPECT_GT(recovered_count, 25 * 25 * 9 / 10) << named.name;
  }
}

TEST(LensUndistortionCalculatorWithNewton, NoneReturnsThePoint) {
  const std::optional<Eigen::Vector2d> point =
      LensUndistortionCalculatorWithNewton::Run({}, Eigen::Vector2d(0.25, -2.0));
  ASSERT_TRUE(point.has_value());
  EXPECT_EQ(*point, Eigen::Vector2d(0.25, -2.0));
}

TEST(LensUndistortionCalculatorWithNewton, FisheyeBeyondNinetyDegreesHasNoPinholePoint) {
  domain::frame::LensDistortion fisheye;
  fisheye.set_model(domain::frame::LensDistortionModel::kEquidistantFisheye);
  EXPECT_FALSE(
      LensUndistortionCalculatorWithNewton::Run(fisheye, Eigen::Vector2d(2.0, 0.0)).has_value());
  const std::optional<Eigen::Vector2d> inside =
      LensUndistortionCalculatorWithNewton::Run(fisheye, Eigen::Vector2d(1.0, 0.0));
  ASSERT_TRUE(inside.has_value());
  EXPECT_NEAR(inside->x(), std::tan(1.0), 1e-12);
}

TEST(LensUndistortionCalculatorWithNewton, FoldedOverOrInvalidInputHasNoSolution) {
  domain::frame::LensDistortion barrel;
  barrel.set_model(domain::frame::LensDistortionModel::kRadialTangential);
  barrel.set_k1(-0.5);
  EXPECT_FALSE(
      LensUndistortionCalculatorWithNewton::Run(barrel, Eigen::Vector2d(0.6, 0.0)).has_value());
  EXPECT_TRUE(
      LensUndistortionCalculatorWithNewton::Run(barrel, Eigen::Vector2d(0.4, 0.0)).has_value());
  const double not_a_number = std::numeric_limits<double>::quiet_NaN();
  EXPECT_FALSE(LensUndistortionCalculatorWithNewton::Run(barrel, Eigen::Vector2d(not_a_number, 0.0))
                   .has_value());
}

}  // namespace phase::core::geometry
