#include "core/io/pose_model/sparse_camera_resolution_converter.h"

#include <gtest/gtest.h>

#include <optional>

namespace phase::core::io {

static domain::frame::SparseCamera CameraOf(domain::frame::SparseCameraModel model,
                                            std::vector<double> params) {
  domain::frame::SparseCamera camera;
  camera.set_camera_id(1);
  camera.set_model(model);
  camera.set_width(4000);
  camera.set_height(3000);
  camera.params() = std::move(params);
  return camera;
}

TEST(SparseCameraResolutionConverterTest, ScalesFocalLengthsAndPrincipalPointButNotDistortion) {
  const std::optional<domain::frame::SparseCamera> opencv = SparseCameraResolutionConverter::Run(
      CameraOf(domain::frame::SparseCameraModel::kOpencv,
               {3000.0, 3100.0, 2000.0, 1500.0, 0.1, -0.2, 0.01, 0.02}),
      2000, 1500);
  ASSERT_TRUE(opencv.has_value());
  EXPECT_EQ(opencv->width(), 2000u);
  EXPECT_EQ(opencv->height(), 1500u);
  EXPECT_EQ(opencv->params(),
            (std::vector<double>{1500.0, 1550.0, 1000.0, 750.0, 0.1, -0.2, 0.01, 0.02}));
}

TEST(SparseCameraResolutionConverterTest, ScalesTheSingleFocalLengthOfARadialCamera) {
  const std::optional<domain::frame::SparseCamera> radial = SparseCameraResolutionConverter::Run(
      CameraOf(domain::frame::SparseCameraModel::kSimpleRadial, {3000.0, 2000.0, 1500.0, 0.05}),
      1000, 750);
  ASSERT_TRUE(radial.has_value());
  EXPECT_EQ(radial->params(), (std::vector<double>{750.0, 500.0, 375.0, 0.05}));
}

TEST(SparseCameraResolutionConverterTest, RefusesAnEmptySizeOrMissingParameters) {
  EXPECT_FALSE(SparseCameraResolutionConverter::Run(
                   CameraOf(domain::frame::SparseCameraModel::kPinhole, {1.0, 2.0}), 10, 10)
                   .has_value());
  EXPECT_FALSE(
      SparseCameraResolutionConverter::Run(
          CameraOf(domain::frame::SparseCameraModel::kPinhole, {1.0, 2.0, 3.0, 4.0}), 0, 10)
          .has_value());
}

}  // namespace phase::core::io
