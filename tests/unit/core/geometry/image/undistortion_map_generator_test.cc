#include "core/geometry/image/undistortion_map_generator.h"

#include <gtest/gtest.h>

#include <memory>
#include <optional>

#include "core/geometry/image/undistorted_pinhole_intrinsics_calculator.h"
#include "domain/frame/distorted_camera.h"

namespace phase::core::geometry {

static domain::frame::DistortedCamera Fisheye() {
  domain::frame::DistortedCamera camera;
  camera.pinhole().set_width(176);
  camera.pinhole().set_height(117);
  camera.pinhole().set_fx(61.5f);
  camera.pinhole().set_fy(61.8f);
  camera.pinhole().set_cx(88.03f);
  camera.pinhole().set_cy(59.0f);
  camera.distortion().set_model(domain::frame::LensDistortionModel::kEquidistantFisheye);
  camera.distortion().set_k1(0.058);
  camera.distortion().set_k2(0.0092);
  camera.distortion().set_k3(-0.0018);
  camera.distortion().set_k4(0.0003);
  return camera;
}

TEST(UndistortionMapGenerator, PinholeToItselfSamplesEveryPixelCenter) {
  domain::frame::DistortedCamera source;
  source.pinhole().set_width(7);
  source.pinhole().set_height(5);
  source.pinhole().set_fx(6.0f);
  source.pinhole().set_fy(6.5f);
  source.pinhole().set_cx(3.5f);
  source.pinhole().set_cy(2.25f);
  const std::shared_ptr<const UndistortionMap> map =
      UndistortionMapGenerator::Run(source, source.pinhole());
  ASSERT_NE(map, nullptr);
  ASSERT_EQ(map->width(), 7);
  ASSERT_EQ(map->height(), 5);
  for (int row = 0; row < 5; ++row) {
    for (int column = 0; column < 7; ++column) {
      EXPECT_NEAR(map->source_x()[static_cast<std::size_t>(row * 7 + column)], column, 1e-5);
      EXPECT_NEAR(map->source_y()[static_cast<std::size_t>(row * 7 + column)], row, 1e-5);
    }
  }
}

TEST(UndistortionMapGenerator, FisheyeTableIsDeterministicAndStaysInsideTheSource) {
  const domain::frame::DistortedCamera source = Fisheye();
  const std::optional<geometry::UndistortedPinholeIntrinsics> intrinsics =
      geometry::UndistortedPinholeIntrinsicsCalculator::Run(source);
  ASSERT_TRUE(intrinsics.has_value());
  const std::shared_ptr<const UndistortionMap> first =
      UndistortionMapGenerator::Run(source, intrinsics->camera());
  const std::shared_ptr<const UndistortionMap> second =
      UndistortionMapGenerator::Run(source, intrinsics->camera());
  ASSERT_NE(first, nullptr);
  ASSERT_NE(second, nullptr);
  EXPECT_EQ(first->source_x(), second->source_x());
  EXPECT_EQ(first->source_y(), second->source_y());
  for (std::size_t index = 0; index < first->source_x().size(); ++index) {
    EXPECT_GE(first->source_x()[index], -1e-3f);
    EXPECT_LE(first->source_x()[index], 175.0f + 1e-3f);
    EXPECT_GE(first->source_y()[index], -1e-3f);
    EXPECT_LE(first->source_y()[index], 116.0f + 1e-3f);
  }
  const float scale = static_cast<float>(intrinsics->focal_scale());
  const std::size_t near_axis = static_cast<std::size_t>(58 * 176 + 87);
  EXPECT_NEAR(first->source_x()[near_axis], 88.03f - 0.5f + (87.5f - 88.03f) / scale, 1e-3f);
  EXPECT_NEAR(first->source_y()[near_axis], 59.0f - 0.5f + (58.5f - 59.0f) / scale, 1e-3f);
}

TEST(UndistortionMapGenerator, InvalidCamerasGiveNoTable) {
  domain::frame::DistortedCamera source = Fisheye();
  domain::frame::PinholeCamera output = source.pinhole();
  output.set_width(0);
  EXPECT_EQ(UndistortionMapGenerator::Run(source, output), nullptr);
  source.pinhole().set_fx(0.0f);
  EXPECT_EQ(UndistortionMapGenerator::Run(source, source.pinhole()), nullptr);
}

}  // namespace phase::core::geometry
