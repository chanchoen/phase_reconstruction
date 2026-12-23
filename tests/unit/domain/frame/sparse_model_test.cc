#include "domain/frame/sparse_model.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <map>
#include <string>
#include <vector>

namespace phase::domain::frame {

TEST(SparseCameraTest, StartsAsAnEmptyPinhole) {
  const SparseCamera camera;
  EXPECT_EQ(camera.camera_id(), 0u);
  EXPECT_EQ(camera.model(), SparseCameraModel::kPinhole);
  EXPECT_EQ(camera.width(), 0u);
  EXPECT_EQ(camera.height(), 0u);
  EXPECT_TRUE(camera.params().empty());
}

TEST(SparseCameraTest, KeepsTheFieldsItIsGiven) {
  SparseCamera camera;
  camera.set_camera_id(3);
  camera.set_model(SparseCameraModel::kOpencv);
  camera.set_width(64);
  camera.set_height(48);
  camera.set_params({50.0, 50.0, 32.0, 24.0});
  EXPECT_EQ(camera.camera_id(), 3u);
  EXPECT_EQ(camera.model(), SparseCameraModel::kOpencv);
  EXPECT_EQ(camera.width(), 64u);
  EXPECT_EQ(camera.height(), 48u);
  EXPECT_EQ(camera.params(), (std::vector<double>{50.0, 50.0, 32.0, 24.0}));
}

TEST(SparseCameraTest, RejectsAnEmptySizeAndNonFiniteParameters) {
  SparseCamera camera;
  EXPECT_FALSE(camera.IsValid());
  camera.set_width(4);
  camera.set_height(4);
  EXPECT_TRUE(camera.IsValid());
  camera.set_params({1.0, std::numeric_limits<double>::infinity()});
  EXPECT_FALSE(camera.IsValid());
}

TEST(SparseCameraTest, ModelDecidesTheParameterLayout) {
  SparseCamera camera;
  camera.set_model(SparseCameraModel::kSimpleRadial);
  EXPECT_EQ(camera.FocalCount(), 1u);
  EXPECT_EQ(camera.DistortionCoefficientCount(), 1u);
  EXPECT_TRUE(camera.IsPinholeFamily());
  camera.set_model(SparseCameraModel::kPinhole);
  EXPECT_EQ(camera.FocalCount(), 2u);
  EXPECT_EQ(camera.DistortionCoefficientCount(), 0u);
  camera.set_model(SparseCameraModel::kFullOpencv);
  EXPECT_EQ(camera.FocalCount(), 2u);
  EXPECT_EQ(camera.DistortionCoefficientCount(), 8u);
  EXPECT_FALSE(camera.IsPinholeFamily());
  camera.set_model(SparseCameraModel::kRadialFisheye);
  EXPECT_EQ(camera.FocalCount(), 1u);
  EXPECT_FALSE(camera.IsPinholeFamily());
}

TEST(SparseCameraTest, MeanFocalLengthAveragesTheFocalValues) {
  SparseCamera camera;
  camera.set_model(SparseCameraModel::kPinhole);
  camera.set_params({500.0, 510.0, 320.0, 240.0});
  EXPECT_DOUBLE_EQ(camera.MeanFocalLength(), 505.0);
  camera.set_model(SparseCameraModel::kSimplePinhole);
  camera.set_params({500.0, 320.0, 240.0});
  EXPECT_DOUBLE_EQ(camera.MeanFocalLength(), 500.0);
}

TEST(SparseImageTest, StartsUnnamedWithTheIdentityPose) {
  const SparseImage image;
  EXPECT_EQ(image.image_id(), 0u);
  EXPECT_EQ(image.camera_id(), 0u);
  EXPECT_TRUE(image.name().empty());
  EXPECT_EQ(image.quaternion_camera_from_world(), Eigen::Vector4d(1.0, 0.0, 0.0, 0.0));
  EXPECT_TRUE(image.translation_camera_from_world().isZero());
  EXPECT_TRUE(image.IsValid());
}

TEST(SparseImageTest, KeepsTheFieldsItIsGiven) {
  SparseImage image;
  image.set_image_id(2);
  image.set_camera_id(3);
  image.set_name("frame_0002.jpg");
  image.set_quaternion_camera_from_world(Eigen::Vector4d(0.0, 1.0, 0.0, 0.0));
  image.set_translation_camera_from_world(Eigen::Vector3d(1.0, 2.0, 3.0));
  EXPECT_EQ(image.image_id(), 2u);
  EXPECT_EQ(image.camera_id(), 3u);
  EXPECT_EQ(image.name(), "frame_0002.jpg");
  EXPECT_EQ(image.quaternion_camera_from_world(), Eigen::Vector4d(0.0, 1.0, 0.0, 0.0));
  EXPECT_EQ(image.translation_camera_from_world(), Eigen::Vector3d(1.0, 2.0, 3.0));
}

TEST(SparseImageTest, RejectsAZeroQuaternionAndANonFiniteTranslation) {
  SparseImage image;
  image.quaternion_camera_from_world().setZero();
  EXPECT_FALSE(image.IsValid());
  image.set_quaternion_camera_from_world(Eigen::Vector4d(1.0, 0.0, 0.0, 0.0));
  image.translation_camera_from_world().x() = std::numeric_limits<double>::quiet_NaN();
  EXPECT_FALSE(image.IsValid());
}

TEST(SparseModelTest, StartsEmpty) {
  const SparseModel model;
  EXPECT_TRUE(model.cameras().empty());
  EXPECT_TRUE(model.images().empty());
  EXPECT_TRUE(model.point_ids().empty());
  EXPECT_EQ(model.point_positions().size(), 0);
  EXPECT_EQ(model.point_colors().size(), 0);
  EXPECT_EQ(model.point_errors().size(), 0);
  EXPECT_EQ(model.point_track_lengths().size(), 0);
  EXPECT_TRUE(model.skipped_camera_ids().empty());
  EXPECT_TRUE(model.skipped_image_ids().empty());
  EXPECT_TRUE(model.skipped_camera_models().empty());
  EXPECT_TRUE(model.skipped_images().empty());
  EXPECT_TRUE(model.IsValid());
}

TEST(SparseModelTest, KeepsTheFieldsItIsGiven) {
  SparseCamera camera;
  camera.set_camera_id(1);
  SparseImage image;
  image.set_name("a.jpg");
  SparseImage skipped;
  skipped.set_name("b.jpg");
  Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3> colors(1, 3);
  colors << 1, 2, 3;
  SparseModel model;
  model.set_cameras({{1, camera}});
  model.set_images({image});
  model.set_point_ids({9});
  model.set_point_positions(Eigen::MatrixXf::Ones(1, 3));
  model.set_point_colors(colors);
  model.set_point_errors(Eigen::VectorXf::Constant(1, 0.5f));
  model.set_point_track_lengths(Eigen::VectorXi::Constant(1, 4));
  model.set_skipped_camera_ids({7});
  model.set_skipped_image_ids({8});
  model.set_skipped_camera_models({{7, "FOV"}});
  model.set_skipped_images({skipped});
  EXPECT_EQ(model.cameras().at(1).camera_id(), 1u);
  ASSERT_EQ(model.images().size(), 1u);
  EXPECT_EQ(model.images()[0].name(), "a.jpg");
  EXPECT_EQ(model.point_ids(), (std::vector<std::uint64_t>{9}));
  EXPECT_EQ(model.point_positions(), Eigen::MatrixXf::Ones(1, 3));
  EXPECT_EQ(model.point_colors(), colors);
  EXPECT_EQ(model.point_errors(), Eigen::VectorXf::Constant(1, 0.5f));
  EXPECT_EQ(model.point_track_lengths(), Eigen::VectorXi::Constant(1, 4));
  EXPECT_EQ(model.skipped_camera_ids(), (std::vector<std::uint32_t>{7}));
  EXPECT_EQ(model.skipped_image_ids(), (std::vector<std::uint32_t>{8}));
  EXPECT_EQ(model.skipped_camera_models(), (std::map<std::uint32_t, std::string>{{7, "FOV"}}));
  ASSERT_EQ(model.skipped_images().size(), 1u);
  EXPECT_EQ(model.skipped_images()[0].name(), "b.jpg");
}

TEST(SparseModelTest, NeedsCamerasKeyedByTheirIdAndFiniteImages) {
  SparseModel model;
  SparseCamera camera;
  camera.set_camera_id(3);
  camera.set_width(64);
  camera.set_height(48);
  camera.set_params({50.0, 50.0, 32.0, 24.0});
  model.cameras().emplace(3, camera);
  EXPECT_TRUE(model.IsValid());
  model.cameras().emplace(4, camera);
  EXPECT_FALSE(model.IsValid());
  model.cameras().erase(4);
  SparseImage image;
  image.set_camera_id(3);
  model.images().push_back(image);
  EXPECT_TRUE(model.IsValid());
  model.images()[0].quaternion_camera_from_world().setZero();
  EXPECT_FALSE(model.IsValid());
}

TEST(SparseModelTest, PointArraysMustHaveOneRowPerPoint) {
  SparseModel model;
  model.set_point_positions(Eigen::MatrixXf::Zero(2, 3));
  model.point_colors().resize(2, 3);
  model.set_point_errors(Eigen::VectorXf::Zero(2));
  EXPECT_TRUE(model.IsValid());
  model.set_point_ids({1, 2});
  model.set_point_track_lengths(Eigen::VectorXi::Constant(2, 3));
  EXPECT_TRUE(model.IsValid());
  model.set_point_errors(Eigen::VectorXf::Zero(1));
  EXPECT_FALSE(model.IsValid());
  model.set_point_errors(Eigen::VectorXf::Zero(2));
  model.set_point_ids({1});
  EXPECT_FALSE(model.IsValid());
}

TEST(SparseModelTest, TrackImageIdsMustListEveryObservationOfTheTracks) {
  SparseModel model;
  model.set_point_positions(Eigen::MatrixXf::Zero(2, 3));
  model.point_colors().resize(2, 3);
  model.set_point_errors(Eigen::VectorXf::Zero(2));
  model.set_point_track_lengths(Eigen::Vector2i(2, 1));
  EXPECT_FALSE(model.HasTrackImageIds()) << "no track image ids";
  EXPECT_TRUE(model.IsValid());
  model.set_point_track_image_ids({4, 5, 4});
  EXPECT_TRUE(model.HasTrackImageIds());
  EXPECT_TRUE(model.IsValid());
  model.set_point_track_image_ids({4, 5});
  EXPECT_FALSE(model.HasTrackImageIds());
  EXPECT_FALSE(model.IsValid());
}

}  // namespace phase::domain::frame
