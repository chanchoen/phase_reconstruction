#include "core/io/pose_model/distorted_camera_converter.h"

#include <gtest/gtest.h>

#include <optional>
#include <vector>

#include "core/io/pose_model/pinhole_camera_converter.h"
#include "domain/frame/distorted_camera.h"
#include "domain/frame/sparse_model.h"

namespace phase::core::io {

static domain::frame::SparseCamera MakeCamera(domain::frame::SparseCameraModel model,
                                              const std::vector<double>& params) {
  domain::frame::SparseCamera camera;
  camera.set_camera_id(3);
  camera.set_model(model);
  camera.set_width(200);
  camera.set_height(160);
  camera.set_params(params);
  return camera;
}

static domain::frame::SparseImage MakeImage() {
  domain::frame::SparseImage image;
  image.set_image_id(1);
  image.set_camera_id(3);
  image.set_name("frame.png");
  image.set_quaternion_camera_from_world(Eigen::Vector4d(0.9, 0.1, -0.3, 0.2));
  image.set_translation_camera_from_world(Eigen::Vector3d(1.5, -2.25, 3.0));
  return image;
}

TEST(DistortedCameraConverter, MapsEveryLensModelInPoseModelParameterOrder) {
  using domain::frame::LensDistortionModel;
  struct Case {
    domain::frame::SparseCameraModel model;
    std::vector<double> params;
    LensDistortionModel expected_model;
    std::vector<double> expected;
  };
  const Case cases[] = {
      {domain::frame::SparseCameraModel::kSimpleRadial,
       {100, 50, 40, 0.1},
       LensDistortionModel::kRadialTangential,
       {100, 100, 50, 40, 0.1, 0, 0, 0, 0, 0, 0, 0}},
      {domain::frame::SparseCameraModel::kRadial,
       {100, 50, 40, 0.1, 0.2},
       LensDistortionModel::kRadialTangential,
       {100, 100, 50, 40, 0.1, 0.2, 0, 0, 0, 0, 0, 0}},
      {domain::frame::SparseCameraModel::kOpencv,
       {100, 110, 50, 40, 0.1, 0.2, 0.3, 0.4},
       LensDistortionModel::kRadialTangential,
       {100, 110, 50, 40, 0.1, 0.2, 0, 0, 0, 0, 0.3, 0.4}},
      {domain::frame::SparseCameraModel::kFullOpencv,
       {100, 110, 50, 40, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8},
       LensDistortionModel::kRadialTangential,
       {100, 110, 50, 40, 0.1, 0.2, 0.5, 0.6, 0.7, 0.8, 0.3, 0.4}},
      {domain::frame::SparseCameraModel::kOpencvFisheye,
       {100, 110, 50, 40, 0.1, 0.2, 0.3, 0.4},
       LensDistortionModel::kEquidistantFisheye,
       {100, 110, 50, 40, 0.1, 0.2, 0.3, 0.4, 0, 0, 0, 0}},
      {domain::frame::SparseCameraModel::kSimpleRadialFisheye,
       {100, 50, 40, 0.1},
       LensDistortionModel::kEquidistantFisheye,
       {100, 100, 50, 40, 0.1, 0, 0, 0, 0, 0, 0, 0}},
      {domain::frame::SparseCameraModel::kRadialFisheye,
       {100, 50, 40, 0.1, 0.2},
       LensDistortionModel::kEquidistantFisheye,
       {100, 100, 50, 40, 0.1, 0.2, 0, 0, 0, 0, 0, 0}},
  };
  for (const auto& test_case : cases) {
    const domain::frame::SparseCamera camera = MakeCamera(test_case.model, test_case.params);
    const std::optional<domain::frame::DistortedCamera> converted =
        DistortedCameraConverter::Run(camera, MakeImage());
    ASSERT_TRUE(converted.has_value()) << static_cast<int>(test_case.model);
    const domain::frame::LensDistortion& distortion = converted->distortion();
    EXPECT_EQ(distortion.model(), test_case.expected_model);
    const std::vector<double> actual = {
        converted->pinhole().fx(), converted->pinhole().fy(), converted->pinhole().cx(),
        converted->pinhole().cy(), distortion.k1(),           distortion.k2(),
        distortion.k3(),           distortion.k4(),           distortion.k5(),
        distortion.k6(),           distortion.p1(),           distortion.p2()};
    for (std::size_t index = 0; index < actual.size(); ++index) {
      EXPECT_NEAR(actual[index], test_case.expected[index], 1e-5)
          << static_cast<int>(test_case.model) << " value " << index;
    }
    EXPECT_TRUE(DistortedCameraConverter::IsDistorted(camera));
  }
}

TEST(DistortedCameraConverter, PoseAndIntrinsicsMatchThePinholeConverter) {
  const domain::frame::SparseCamera pinhole =
      MakeCamera(domain::frame::SparseCameraModel::kPinhole, {100, 110, 50, 40});
  const domain::frame::SparseCamera fisheye = MakeCamera(
      domain::frame::SparseCameraModel::kOpencvFisheye, {100, 110, 50, 40, 0.1, 0.0, 0.0, 0.0});
  const std::optional<domain::frame::PinholeCamera> expected =
      PinholeCameraConverter::Run(pinhole, MakeImage());
  const std::optional<domain::frame::DistortedCamera> converted =
      DistortedCameraConverter::Run(fisheye, MakeImage());
  ASSERT_TRUE(expected.has_value());
  ASSERT_TRUE(converted.has_value());
  EXPECT_EQ(converted->pinhole().rotation_camera_from_world(),
            expected->rotation_camera_from_world());
  EXPECT_EQ(converted->pinhole().translation_camera_from_world(),
            expected->translation_camera_from_world());
  EXPECT_EQ(converted->pinhole().fx(), expected->fx());
  EXPECT_EQ(converted->pinhole().width(), expected->width());
}

TEST(DistortedCameraConverter, NegligibleRadialDistortionIsAPinholeButAFisheyeNeverIs) {
  const domain::frame::SparseCamera opencv = MakeCamera(
      domain::frame::SparseCameraModel::kOpencv, {100, 110, 50, 40, 1e-12, 0.0, 0.0, -1e-12});
  const std::optional<domain::frame::DistortedCamera> radial =
      DistortedCameraConverter::Run(opencv, MakeImage());
  ASSERT_TRUE(radial.has_value());
  EXPECT_EQ(radial->distortion().model(), domain::frame::LensDistortionModel::kNone);
  EXPECT_FALSE(DistortedCameraConverter::IsDistorted(opencv));

  const domain::frame::SparseCamera fisheye = MakeCamera(
      domain::frame::SparseCameraModel::kOpencvFisheye, {100, 110, 50, 40, 0.0, 0.0, 0.0, 0.0});
  const std::optional<domain::frame::DistortedCamera> equidistant =
      DistortedCameraConverter::Run(fisheye, MakeImage());
  ASSERT_TRUE(equidistant.has_value());
  EXPECT_EQ(equidistant->distortion().model(),
            domain::frame::LensDistortionModel::kEquidistantFisheye);
  EXPECT_TRUE(DistortedCameraConverter::IsDistorted(fisheye));
  EXPECT_FALSE(PinholeCameraConverter::Run(fisheye, MakeImage()).has_value());
}

TEST(DistortedCameraConverter, InvalidCamerasReturnNothing) {
  EXPECT_FALSE(
      DistortedCameraConverter::Run(
          MakeCamera(domain::frame::SparseCameraModel::kOpencvFisheye, {100, 110, 50, 40, 0.1}),
          MakeImage())
          .has_value());
  EXPECT_FALSE(DistortedCameraConverter::IsDistorted(
      MakeCamera(domain::frame::SparseCameraModel::kOpencvFisheye, {100, 110, 50, 40, 0.1})));
  EXPECT_FALSE(DistortedCameraConverter::Run(
                   MakeCamera(domain::frame::SparseCameraModel::kRadial, {0.0, 50, 40, 0.1, 0.2}),
                   MakeImage())
                   .has_value());
  domain::frame::SparseImage other_camera = MakeImage();
  other_camera.set_camera_id(4);
  EXPECT_FALSE(DistortedCameraConverter::Run(
                   MakeCamera(domain::frame::SparseCameraModel::kRadial, {100, 50, 40, 0.1, 0.2}),
                   other_camera)
                   .has_value());
}

}  // namespace phase::core::io
