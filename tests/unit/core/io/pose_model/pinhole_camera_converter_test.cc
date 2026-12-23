#include "core/io/pose_model/pinhole_camera_converter.h"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <numbers>
#include <optional>
#include <vector>

#include "core/geometry/projection/camera_point_projector.h"
#include "domain/frame/pinhole_camera.h"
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

static domain::frame::SparseImage MakeImage(const Eigen::Vector4d& quaternion,
                                            const Eigen::Vector3d& translation) {
  domain::frame::SparseImage image;
  image.set_image_id(1);
  image.set_camera_id(3);
  image.set_name("frame.png");
  image.set_quaternion_camera_from_world(quaternion);
  image.set_translation_camera_from_world(translation);
  return image;
}

static Eigen::Vector2f Project(const domain::frame::PinholeCamera& camera,
                               const Eigen::Vector3f& point) {
  const geometry::CameraPointProjection projection =
      geometry::CameraPointProjector::Run(point, camera);
  EXPECT_TRUE(projection.is_in_front());
  return projection.pixel();
}

TEST(PinholeCameraConverter, QuarterTurnAboutZProjectsToHandDerivedPixel) {
  constexpr float kPixelTolerance = 1e-4f;
  const double half_angle = std::numbers::pi / 4.0;
  const domain::frame::SparseCamera camera =
      MakeCamera(domain::frame::SparseCameraModel::kPinhole, {100.0, 100.0, 50.0, 40.0});
  const domain::frame::SparseImage image =
      MakeImage(Eigen::Vector4d(std::cos(half_angle), 0.0, 0.0, std::sin(half_angle)),
                Eigen::Vector3d::Zero());
  const std::optional<domain::frame::PinholeCamera> pinhole =
      PinholeCameraConverter::Run(camera, image);
  ASSERT_TRUE(pinhole.has_value());

  const Eigen::Vector2f pixel = Project(*pinhole, Eigen::Vector3f(1.0f, 0.0f, 5.0f));
  EXPECT_NEAR(pixel.x(), 50.0f, kPixelTolerance);
  EXPECT_NEAR(pixel.y(), 60.0f, kPixelTolerance);
}

TEST(PinholeCameraConverter, TranslationIsCameraFromWorld) {
  constexpr float kPixelTolerance = 1e-4f;
  const domain::frame::SparseCamera camera =
      MakeCamera(domain::frame::SparseCameraModel::kPinhole, {100.0, 80.0, 50.0, 40.0});
  const domain::frame::SparseImage image =
      MakeImage(Eigen::Vector4d(1.0, 0.0, 0.0, 0.0), Eigen::Vector3d(1.0, 2.0, 3.0));
  const std::optional<domain::frame::PinholeCamera> pinhole =
      PinholeCameraConverter::Run(camera, image);
  ASSERT_TRUE(pinhole.has_value());
  const Eigen::Vector2f pixel = Project(*pinhole, Eigen::Vector3f(1.0f, -2.0f, 7.0f));
  EXPECT_NEAR(pixel.x(), 70.0f, kPixelTolerance);
  EXPECT_NEAR(pixel.y(), 40.0f, kPixelTolerance);
}

TEST(PinholeCameraConverter, LookAtCameraHasExpectedImageDirections) {
  constexpr float kPixelTolerance = 1e-4f;
  Eigen::Matrix3d rotation_camera_from_world;
  rotation_camera_from_world << 1.0, 0.0, 0.0, 0.0, 0.0, -1.0, 0.0, 1.0, 0.0;
  const Eigen::Vector3d center(0.0, -10.0, 1.5);
  const Eigen::Quaterniond quaternion(rotation_camera_from_world);
  const domain::frame::SparseCamera camera =
      MakeCamera(domain::frame::SparseCameraModel::kSimplePinhole, {120.0, 100.0, 80.0});
  const domain::frame::SparseImage image =
      MakeImage(Eigen::Vector4d(quaternion.w(), quaternion.x(), quaternion.y(), quaternion.z()),
                -rotation_camera_from_world * center);
  const std::optional<domain::frame::PinholeCamera> pinhole =
      PinholeCameraConverter::Run(camera, image);
  ASSERT_TRUE(pinhole.has_value());
  EXPECT_TRUE(pinhole->rotation_camera_from_world().isApprox(
      rotation_camera_from_world.cast<float>(), 1e-6f));

  const Eigen::Vector2f straight_ahead = Project(*pinhole, Eigen::Vector3f(0.0f, 0.0f, 1.5f));
  EXPECT_NEAR(straight_ahead.x(), 100.0f, kPixelTolerance);
  EXPECT_NEAR(straight_ahead.y(), 80.0f, kPixelTolerance);

  const Eigen::Vector2f right = Project(*pinhole, Eigen::Vector3f(1.0f, 0.0f, 1.5f));
  EXPECT_NEAR(right.x(), 100.0f + 12.0f, kPixelTolerance);
  EXPECT_NEAR(right.y(), 80.0f, kPixelTolerance);

  const Eigen::Vector2f above = Project(*pinhole, Eigen::Vector3f(0.0f, 0.0f, 2.5f));
  EXPECT_NEAR(above.x(), 100.0f, kPixelTolerance);
  EXPECT_NEAR(above.y(), 80.0f - 12.0f, kPixelTolerance);

  const geometry::CameraPointProjection behind =
      geometry::CameraPointProjector::Run(Eigen::Vector3f(0.0f, -20.0f, 1.5f), *pinhole);
  EXPECT_FALSE(behind.is_in_front());
}

TEST(PinholeCameraConverter, IntrinsicsMapWithoutHalfPixelShift) {
  const domain::frame::SparseImage image =
      MakeImage(Eigen::Vector4d(1.0, 0.0, 0.0, 0.0), Eigen::Vector3d::Zero());
  const std::optional<domain::frame::PinholeCamera> simple = PinholeCameraConverter::Run(
      MakeCamera(domain::frame::SparseCameraModel::kSimplePinhole, {150.0, 99.5, 79.5}), image);
  ASSERT_TRUE(simple.has_value());
  EXPECT_EQ(simple->width(), 200);
  EXPECT_EQ(simple->height(), 160);
  EXPECT_EQ(simple->fx(), 150.0f);
  EXPECT_EQ(simple->fy(), 150.0f);
  EXPECT_EQ(simple->cx(), 99.5f);
  EXPECT_EQ(simple->cy(), 79.5f);
  EXPECT_TRUE(simple->rotation_camera_from_world().isIdentity());

  const std::optional<domain::frame::PinholeCamera> pinhole = PinholeCameraConverter::Run(
      MakeCamera(domain::frame::SparseCameraModel::kPinhole, {150.0, 151.0, 100.0, 80.0}), image);
  ASSERT_TRUE(pinhole.has_value());
  EXPECT_EQ(pinhole->fx(), 150.0f);
  EXPECT_EQ(pinhole->fy(), 151.0f);
  EXPECT_EQ(pinhole->cx(), 100.0f);
  EXPECT_EQ(pinhole->cy(), 80.0f);
}

TEST(PinholeCameraConverter, DistortedModelsConvertOnlyWhenDistortionIsNegligible) {
  const domain::frame::SparseImage image =
      MakeImage(Eigen::Vector4d(1.0, 0.0, 0.0, 0.0), Eigen::Vector3d::Zero());
  const std::optional<domain::frame::PinholeCamera> radial_zero = PinholeCameraConverter::Run(
      MakeCamera(domain::frame::SparseCameraModel::kSimpleRadial, {150.0, 100.0, 80.0, 0.0}),
      image);
  ASSERT_TRUE(radial_zero.has_value());
  EXPECT_EQ(radial_zero->fx(), 150.0f);
  EXPECT_EQ(radial_zero->fy(), 150.0f);
  EXPECT_EQ(radial_zero->cx(), 100.0f);
  EXPECT_TRUE(
      PinholeCameraConverter::Run(
          MakeCamera(domain::frame::SparseCameraModel::kSimpleRadial, {150.0, 100.0, 80.0, -5e-10}),
          image)
          .has_value());
  EXPECT_FALSE(
      PinholeCameraConverter::Run(
          MakeCamera(domain::frame::SparseCameraModel::kSimpleRadial, {150.0, 100.0, 80.0, 1e-3}),
          image)
          .has_value());

  const std::optional<domain::frame::PinholeCamera> opencv_zero =
      PinholeCameraConverter::Run(MakeCamera(domain::frame::SparseCameraModel::kOpencv,
                                             {150.0, 151.0, 100.0, 80.0, 0.0, 0.0, 0.0, 0.0}),
                                  image);
  ASSERT_TRUE(opencv_zero.has_value());
  EXPECT_EQ(opencv_zero->fy(), 151.0f);
  EXPECT_EQ(opencv_zero->cy(), 80.0f);
  for (int distortion = 4; distortion < 8; ++distortion) {
    std::vector<double> params = {150.0, 151.0, 100.0, 80.0, 0.0, 0.0, 0.0, 0.0};
    params[static_cast<std::size_t>(distortion)] = 1e-6;
    EXPECT_FALSE(PinholeCameraConverter::Run(
                     MakeCamera(domain::frame::SparseCameraModel::kOpencv, params), image)
                     .has_value())
        << distortion;
    params[static_cast<std::size_t>(distortion)] = std::numeric_limits<double>::quiet_NaN();
    EXPECT_FALSE(PinholeCameraConverter::Run(
                     MakeCamera(domain::frame::SparseCameraModel::kOpencv, params), image)
                     .has_value())
        << distortion;
  }
}

TEST(PinholeCameraConverter, QuaternionIsNormalized) {
  const domain::frame::SparseCamera camera =
      MakeCamera(domain::frame::SparseCameraModel::kPinhole, {100.0, 100.0, 50.0, 40.0});
  const Eigen::Vector4d unit = Eigen::Vector4d(0.9, 0.1, -0.3, 0.2).normalized();
  const std::optional<domain::frame::PinholeCamera> from_unit =
      PinholeCameraConverter::Run(camera, MakeImage(unit, Eigen::Vector3d(0.5, 0.0, 2.0)));
  const std::optional<domain::frame::PinholeCamera> from_scaled =
      PinholeCameraConverter::Run(camera, MakeImage(3.0 * unit, Eigen::Vector3d(0.5, 0.0, 2.0)));
  ASSERT_TRUE(from_unit.has_value());
  ASSERT_TRUE(from_scaled.has_value());
  EXPECT_TRUE(from_unit->rotation_camera_from_world().isApprox(
      from_scaled->rotation_camera_from_world(), 1e-6f));
  const Eigen::Matrix3f rotation = from_unit->rotation_camera_from_world();
  EXPECT_TRUE((rotation * rotation.transpose()).isIdentity(1e-6f));
  EXPECT_NEAR(rotation.determinant(), 1.0f, 1e-6f);
  const Eigen::Matrix3d expected =
      Eigen::Quaterniond(unit(0), unit(1), unit(2), unit(3)).toRotationMatrix();
  EXPECT_TRUE(rotation.isApprox(expected.cast<float>(), 1e-6f));
}

TEST(PinholeCameraConverter, InvalidInputsReturnNullopt) {
  const domain::frame::SparseCamera camera =
      MakeCamera(domain::frame::SparseCameraModel::kPinhole, {100.0, 100.0, 50.0, 40.0});
  const domain::frame::SparseImage image =
      MakeImage(Eigen::Vector4d(1.0, 0.0, 0.0, 0.0), Eigen::Vector3d::Zero());
  ASSERT_TRUE(PinholeCameraConverter::Run(camera, image).has_value());

  domain::frame::SparseImage other_camera = image;
  other_camera.set_camera_id(4);
  EXPECT_FALSE(PinholeCameraConverter::Run(camera, other_camera).has_value());

  domain::frame::SparseImage zero_quaternion = image;
  zero_quaternion.quaternion_camera_from_world().setZero();
  EXPECT_FALSE(PinholeCameraConverter::Run(camera, zero_quaternion).has_value());

  domain::frame::SparseImage bad_translation = image;
  bad_translation.translation_camera_from_world().x() = std::numeric_limits<double>::infinity();
  EXPECT_FALSE(PinholeCameraConverter::Run(camera, bad_translation).has_value());

  domain::frame::SparseCamera short_params = camera;
  short_params.params().pop_back();
  EXPECT_FALSE(PinholeCameraConverter::Run(short_params, image).has_value());

  domain::frame::SparseCamera negative_focal = camera;
  negative_focal.params()[0] = -100.0;
  EXPECT_FALSE(PinholeCameraConverter::Run(negative_focal, image).has_value());

  domain::frame::SparseCamera huge = camera;
  huge.set_width(std::uint64_t{1} << 40);
  EXPECT_FALSE(PinholeCameraConverter::Run(huge, image).has_value());

  domain::frame::SparseCamera empty = camera;
  empty.set_height(0);
  EXPECT_FALSE(PinholeCameraConverter::Run(empty, image).has_value());
}

}  // namespace phase::core::io
