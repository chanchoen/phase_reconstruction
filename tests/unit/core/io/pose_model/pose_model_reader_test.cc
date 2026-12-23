#include "core/io/pose_model/pose_model_reader.h"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include "pose_model_test_support.h"

namespace phase::core::io {

using test_support::ScopedTempDirectory;
using test_support::TestCamera;
using test_support::TestImage;
using test_support::TestModel;
using test_support::TestPoint;

static TestModel MakeReferenceModel() {
  TestModel model;
  model.cameras = {
      {7, 1, "PINHOLE", 640, 480, {500.25, 501.5, 320.125, 240.75}},
      {2, 0, "SIMPLE_PINHOLE", 800, 600, {700.0, 400.5, 299.5}},
      {3, 2, "SIMPLE_RADIAL", 1024, 768, {900.0, 512.0, 384.0, -0.0125}},
      {9, 4, "OPENCV", 1920, 1080, {1500.0, 1499.0, 960.5, 540.25, 0.1, -0.02, 0.001, -0.0005}},
  };
  model.images = {
      {11,
       {0.9, 0.1, -0.3, 0.2},
       {1.5, -2.25, 3.0},
       7,
       "frame_000011.png",
       {{10.5, 20.25, 0}, {30.0, 40.0, -1}, {50.75, 60.5, 2}}},
      {4, {1.0, 0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}, 2, "sub/dir/frame_4.jpg", {}},
      {5, {0.5, 0.5, 0.5, 0.5}, {-1.0, 0.5, 7.125}, 9, "frame_5.jpg", {{1.0, 2.0, 1}}},
  };
  model.points = {
      {0, {1.25, -2.5, 3.75}, {255, 0, 128}, 0.5, {{11, 0}, {5, 0}}},
      {1, {-0.125, 4.0, 10.5}, {1, 2, 3}, 1.75, {{5, 0}}},
      {2, {100.0, 200.0, -300.0}, {64, 128, 192}, -1.0, {}},
      {42, {0.0, 0.0, 0.0}, {9, 8, 7}, 0.0, {{11, 2}, {4, 9}, {5, 3}}},
  };
  return model;
}

static void ExpectMatchesReferenceModel(const domain::frame::SparseModel& model) {
  const TestModel reference = MakeReferenceModel();
  ASSERT_EQ(model.cameras().size(), reference.cameras.size());
  for (const auto& expected : reference.cameras) {
    ASSERT_TRUE(model.cameras().contains(expected.camera_id)) << expected.camera_id;
    const domain::frame::SparseCamera& camera = model.cameras().at(expected.camera_id);
    EXPECT_EQ(camera.camera_id(), expected.camera_id);
    EXPECT_EQ(static_cast<int>(camera.model()), expected.model_id);
    EXPECT_EQ(camera.width(), expected.width);
    EXPECT_EQ(camera.height(), expected.height);
    EXPECT_EQ(camera.params(), expected.params);
  }

  ASSERT_EQ(model.images().size(), reference.images.size());
  for (std::size_t index = 0; index < reference.images.size(); ++index) {
    const TestImage& expected = reference.images[index];
    const domain::frame::SparseImage& image = model.images()[index];
    EXPECT_EQ(image.image_id(), expected.image_id);
    EXPECT_EQ(image.camera_id(), expected.camera_id);
    EXPECT_EQ(image.name(), expected.name);
    for (int component = 0; component < 4; ++component) {
      EXPECT_EQ(image.quaternion_camera_from_world()(component),
                expected.quaternion[static_cast<std::size_t>(component)]);
    }
    for (int axis = 0; axis < 3; ++axis) {
      EXPECT_EQ(image.translation_camera_from_world()(axis),
                expected.translation[static_cast<std::size_t>(axis)]);
    }
  }

  const Eigen::Index count = static_cast<Eigen::Index>(reference.points.size());
  ASSERT_EQ(model.point_positions().rows(), count);
  ASSERT_EQ(model.point_positions().cols(), 3);
  ASSERT_EQ(model.point_colors().rows(), count);
  ASSERT_EQ(model.point_errors().size(), count);
  ASSERT_EQ(model.point_track_lengths().size(), count);
  ASSERT_EQ(model.point_ids().size(), reference.points.size());
  for (Eigen::Index row = 0; row < count; ++row) {
    const TestPoint& expected = reference.points[static_cast<std::size_t>(row)];
    EXPECT_EQ(model.point_ids()[static_cast<std::size_t>(row)], expected.point_id);
    for (int axis = 0; axis < 3; ++axis) {
      const std::size_t index = static_cast<std::size_t>(axis);
      EXPECT_EQ(model.point_positions()(row, axis), static_cast<float>(expected.position[index]));
      EXPECT_EQ(model.point_colors()(row, axis), expected.color[index]);
    }
    EXPECT_EQ(model.point_errors()(row), static_cast<float>(expected.error));
    EXPECT_EQ(model.point_track_lengths()(row), static_cast<int>(expected.track.size()));
  }
  std::vector<std::uint32_t> track_image_ids;
  for (const TestPoint& point : reference.points) {
    for (const std::pair<std::uint32_t, std::uint32_t>& element : point.track) {
      track_image_ids.push_back(element.first);
    }
  }
  EXPECT_EQ(model.point_track_image_ids(), track_image_ids);
  EXPECT_TRUE(model.skipped_camera_ids().empty());
  EXPECT_TRUE(model.skipped_image_ids().empty());
}

static TestModel ModelWithAnUnsupportedCamera() {
  TestModel model;
  TestCamera pinhole;
  pinhole.camera_id = 1;
  pinhole.model_id = 1;
  pinhole.model_name = "PINHOLE";
  pinhole.width = 64;
  pinhole.height = 48;
  pinhole.params = {50.0, 50.0, 32.0, 24.0};
  TestCamera prism;
  prism.camera_id = 2;
  prism.model_id = 10;
  prism.model_name = "THIN_PRISM_FISHEYE";
  prism.width = 64;
  prism.height = 48;
  prism.params = std::vector<double>(12, 0.01);
  model.cameras = {pinhole, prism};
  TestImage kept;
  kept.image_id = 1;
  kept.camera_id = 1;
  kept.name = "kept.png";
  TestImage dropped;
  dropped.image_id = 2;
  dropped.camera_id = 2;
  dropped.name = "dropped.png";
  model.images = {kept, dropped};
  TestPoint point;
  point.point_id = 1;
  point.track = {{1, 0}};
  model.points = {point};
  return model;
}

static void WriteModel(const std::filesystem::path& path, const TestModel& model, bool is_binary) {
  if (is_binary) {
    test_support::WriteBinaryModel(path, model);
  } else {
    test_support::WriteTextModel(path, model);
  }
}

TEST(PoseModelReader, BinaryModelReadsEveryField) {
  ScopedTempDirectory directory;
  test_support::WriteBinaryModel(directory.path(), MakeReferenceModel());
  const std::shared_ptr<domain::frame::SparseModel> model = PoseModelReader::Run(directory.path());
  ASSERT_NE(model, nullptr);
  ExpectMatchesReferenceModel(*model);
}

TEST(PoseModelReader, TextModelReadsEveryField) {
  ScopedTempDirectory directory;
  test_support::WriteTextModel(directory.path(), MakeReferenceModel());
  const std::shared_ptr<domain::frame::SparseModel> model = PoseModelReader::Run(directory.path());
  ASSERT_NE(model, nullptr);
  ExpectMatchesReferenceModel(*model);
}

TEST(PoseModelReader, BinaryIsPreferredWhenBothFormatsExist) {
  ScopedTempDirectory directory;
  test_support::WriteBinaryModel(directory.path(), MakeReferenceModel());
  TestModel other = MakeReferenceModel();
  other.points.clear();
  test_support::WriteTextModel(directory.path(), other);
  const std::shared_ptr<domain::frame::SparseModel> model = PoseModelReader::Run(directory.path());
  ASSERT_NE(model, nullptr);
  EXPECT_EQ(model->point_positions().rows(), 4);
}

TEST(PoseModelReader, EmptyModelIsAllowed) {
  for (const auto& binary : {true, false}) {
    ScopedTempDirectory directory;
    TestModel empty;
    if (binary) {
      test_support::WriteBinaryModel(directory.path(), empty);
    } else {
      test_support::WriteTextModel(directory.path(), empty);
    }
    const std::shared_ptr<domain::frame::SparseModel> model =
        PoseModelReader::Run(directory.path());
    ASSERT_NE(model, nullptr) << binary;
    EXPECT_TRUE(model->cameras().empty());
    EXPECT_TRUE(model->images().empty());
    EXPECT_EQ(model->point_positions().rows(), 0);
    EXPECT_EQ(model->point_positions().cols(), 3);
    EXPECT_EQ(model->point_colors().rows(), 0);
  }
}

TEST(PoseModelReader, EmptyPointsWithCamerasAndImagesIsAllowed) {
  ScopedTempDirectory directory;
  TestModel model = MakeReferenceModel();
  model.points.clear();
  test_support::WriteBinaryModel(directory.path(), model);
  const std::shared_ptr<domain::frame::SparseModel> read = PoseModelReader::Run(directory.path());
  ASSERT_NE(read, nullptr);
  EXPECT_EQ(read->images().size(), 3u);
  EXPECT_EQ(read->point_positions().rows(), 0);
}

TEST(PoseModelReader, MissingDirectoryOrFileReturnsNull) {
  ScopedTempDirectory directory;
  EXPECT_EQ(PoseModelReader::Run(directory.path() / "does_not_exist"), nullptr);
  EXPECT_EQ(PoseModelReader::Run(directory.path()), nullptr);
  for (const auto* missing : {"cameras", "images", "points3D"}) {
    for (const auto& binary : {true, false}) {
      ScopedTempDirectory model_directory;
      const std::string extension = binary ? ".bin" : ".txt";
      if (binary) {
        test_support::WriteBinaryModel(model_directory.path(), MakeReferenceModel());
      } else {
        test_support::WriteTextModel(model_directory.path(), MakeReferenceModel());
      }
      std::filesystem::remove(model_directory.path() / (std::string(missing) + extension));
      EXPECT_EQ(PoseModelReader::Run(model_directory.path()), nullptr) << missing << extension;
    }
  }
}

TEST(PoseModelReader, EveryBinaryTruncationReturnsNull) {
  ScopedTempDirectory directory;
  test_support::WriteBinaryModel(directory.path(), MakeReferenceModel());
  for (const auto* file : {"cameras.bin", "images.bin", "points3D.bin"}) {
    const std::filesystem::path path = directory.path() / file;
    const std::string original = test_support::ReadFile(path);
    for (std::size_t length = 0; length < original.size(); ++length) {
      test_support::WriteFile(path, original.substr(0, length));
      EXPECT_EQ(PoseModelReader::Run(directory.path()), nullptr) << file << " " << length;
    }
    test_support::WriteFile(path, original);
    ASSERT_NE(PoseModelReader::Run(directory.path()), nullptr);
  }
}

TEST(PoseModelReader, TrailingBytesReturnNull) {
  ScopedTempDirectory directory;
  test_support::WriteBinaryModel(directory.path(), MakeReferenceModel());
  for (const auto* file : {"cameras.bin", "images.bin", "points3D.bin"}) {
    const std::filesystem::path path = directory.path() / file;
    const std::string original = test_support::ReadFile(path);
    test_support::WriteFile(path, original + std::string(1, '\0'));
    EXPECT_EQ(PoseModelReader::Run(directory.path()), nullptr) << file;
    test_support::WriteFile(path, original);
  }
}

TEST(PoseModelReader, CorruptCountsReturnNull) {
  ScopedTempDirectory directory;
  test_support::WriteBinaryModel(directory.path(), MakeReferenceModel());
  const std::filesystem::path path = directory.path() / "points3D.bin";
  std::string bytes = test_support::ReadFile(path);
  for (int index = 0; index < 8; ++index) {
    bytes[static_cast<std::size_t>(index)] = static_cast<char>(0xff);
  }
  test_support::WriteFile(path, bytes);
  EXPECT_EQ(PoseModelReader::Run(directory.path()), nullptr);

  test_support::WriteBinaryModel(directory.path(), MakeReferenceModel());
  TestModel model = MakeReferenceModel();
  model.images[0].name.clear();
  test_support::WriteFile(directory.path() / "images.bin",
                          test_support::EncodeImagesBinary(model.images));
  EXPECT_EQ(PoseModelReader::Run(directory.path()), nullptr);
}

TEST(PoseModelReader, KnownUnsupportedCameraModelsAreSkippedWithTheirImages) {
  for (const auto& binary : {true, false}) {
    ScopedTempDirectory directory;
    TestModel model = MakeReferenceModel();
    model.cameras.push_back({20, 7, "FOV", 640, 480, {500.0, 500.0, 320.0, 240.0, 0.9}});
    model.cameras.push_back(
        {21, 10, "THIN_PRISM_FISHEYE", 640, 480, {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}});
    model.cameras.push_back({22,
                             11,
                             "RAD_TAN_THIN_PRISM_FISHEYE",
                             640,
                             480,
                             {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16}});
    model.images.push_back({30, {1.0, 0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}, 20, "fov.png", {}});
    model.images.push_back({31, {1.0, 0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}, 22, "prism.png", {}});
    if (binary) {
      test_support::WriteBinaryModel(directory.path(), model);
    } else {
      test_support::WriteTextModel(directory.path(), model);
    }
    const std::shared_ptr<domain::frame::SparseModel> read = PoseModelReader::Run(directory.path());
    ASSERT_NE(read, nullptr) << binary;
    EXPECT_EQ(read->cameras().size(), 4u);
    EXPECT_FALSE(read->cameras().contains(20));
    EXPECT_EQ(read->skipped_camera_ids(), (std::vector<std::uint32_t>{20, 21, 22}));
    EXPECT_EQ(read->skipped_image_ids(), (std::vector<std::uint32_t>{30, 31}));
    EXPECT_EQ(read->images().size(), 3u);
    EXPECT_EQ(read->point_positions().rows(), 4);
  }
}

TEST(PoseModelReader, LensCameraModelsAreReadWithTheirParameters) {
  for (const auto& binary : {true, false}) {
    ScopedTempDirectory directory;
    TestModel model = MakeReferenceModel();
    model.cameras.push_back({20, 3, "RADIAL", 640, 480, {500.0, 320.0, 240.0, 0.1, 0.01}});
    model.cameras.push_back(
        {21, 6, "FULL_OPENCV", 640, 480, {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}});
    model.cameras.push_back({22, 5, "OPENCV_FISHEYE", 640, 480, {1, 2, 3, 4, 5, 6, 7, 8}});
    model.cameras.push_back({23, 8, "SIMPLE_RADIAL_FISHEYE", 640, 480, {1, 2, 3, 4}});
    model.cameras.push_back({24, 9, "RADIAL_FISHEYE", 640, 480, {1, 2, 3, 4, 5}});
    model.images.push_back({30, {1.0, 0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}, 20, "radial.png", {}});
    model.images.push_back({31, {1.0, 0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}, 22, "fisheye.png", {}});
    if (binary) {
      test_support::WriteBinaryModel(directory.path(), model);
    } else {
      test_support::WriteTextModel(directory.path(), model);
    }
    const std::shared_ptr<domain::frame::SparseModel> read = PoseModelReader::Run(directory.path());
    ASSERT_NE(read, nullptr) << binary;
    EXPECT_TRUE(read->skipped_camera_ids().empty());
    EXPECT_TRUE(read->skipped_image_ids().empty());
    ASSERT_EQ(read->cameras().size(), 9u);
    EXPECT_EQ(read->cameras().at(20).model(), domain::frame::SparseCameraModel::kRadial);
    EXPECT_EQ(read->cameras().at(21).model(), domain::frame::SparseCameraModel::kFullOpencv);
    EXPECT_EQ(read->cameras().at(22).model(), domain::frame::SparseCameraModel::kOpencvFisheye);
    EXPECT_EQ(read->cameras().at(23).model(),
              domain::frame::SparseCameraModel::kSimpleRadialFisheye);
    EXPECT_EQ(read->cameras().at(24).model(), domain::frame::SparseCameraModel::kRadialFisheye);
    EXPECT_EQ(read->cameras().at(21).params(),
              (std::vector<double>{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}));
    EXPECT_EQ(read->cameras().at(22).params(), (std::vector<double>{1, 2, 3, 4, 5, 6, 7, 8}));
    EXPECT_EQ(read->images().size(), 5u);
  }
}

TEST(PoseModelReader, UnknownBinaryCameraModelIdFailsTheRead) {
  ScopedTempDirectory directory;
  TestModel model = MakeReferenceModel();
  model.cameras.push_back({20, 99, "", 640, 480, {500.0, 320.0, 240.0}});
  test_support::WriteBinaryModel(directory.path(), model);
  EXPECT_EQ(PoseModelReader::Run(directory.path()), nullptr);

  model.cameras.back().model_id = -1;
  test_support::WriteBinaryModel(directory.path(), model);
  EXPECT_EQ(PoseModelReader::Run(directory.path()), nullptr);
}

TEST(PoseModelReader, UnknownTextCameraModelNameIsSkipped) {
  ScopedTempDirectory directory;
  TestModel model = MakeReferenceModel();
  model.cameras.push_back({20, 99, "SOME_FUTURE_MODEL", 640, 480, {1.0, 2.0}});
  test_support::WriteTextModel(directory.path(), model);
  const std::shared_ptr<domain::frame::SparseModel> read = PoseModelReader::Run(directory.path());
  ASSERT_NE(read, nullptr);
  EXPECT_EQ(read->skipped_camera_ids(), (std::vector<std::uint32_t>{20}));
}

TEST(PoseModelReader, InconsistentReferencesReturnNull) {
  for (const auto& binary : {true, false}) {
    ScopedTempDirectory directory;
    TestModel undefined_camera = MakeReferenceModel();
    undefined_camera.images[1].camera_id = 1234;
    WriteModel(directory.path(), undefined_camera, binary);
    EXPECT_EQ(PoseModelReader::Run(directory.path()), nullptr) << binary;

    TestModel duplicate_camera = MakeReferenceModel();
    duplicate_camera.cameras.push_back(duplicate_camera.cameras.front());
    WriteModel(directory.path(), duplicate_camera, binary);
    EXPECT_EQ(PoseModelReader::Run(directory.path()), nullptr) << binary;

    TestModel duplicate_image = MakeReferenceModel();
    duplicate_image.images.push_back(duplicate_image.images.front());
    WriteModel(directory.path(), duplicate_image, binary);
    EXPECT_EQ(PoseModelReader::Run(directory.path()), nullptr) << binary;

    TestModel zero_size = MakeReferenceModel();
    zero_size.cameras[0].width = 0;
    WriteModel(directory.path(), zero_size, binary);
    EXPECT_EQ(PoseModelReader::Run(directory.path()), nullptr) << binary;
  }
}

TEST(PoseModelReader, NonFiniteBinaryValuesReturnNull) {
  ScopedTempDirectory directory;
  const double nan = std::numeric_limits<double>::quiet_NaN();
  TestModel bad_camera = MakeReferenceModel();
  bad_camera.cameras[0].params[0] = nan;
  test_support::WriteBinaryModel(directory.path(), bad_camera);
  EXPECT_EQ(PoseModelReader::Run(directory.path()), nullptr);

  TestModel bad_pose = MakeReferenceModel();
  bad_pose.images[0].translation[1] = std::numeric_limits<double>::infinity();
  test_support::WriteBinaryModel(directory.path(), bad_pose);
  EXPECT_EQ(PoseModelReader::Run(directory.path()), nullptr);

  TestModel bad_point = MakeReferenceModel();
  bad_point.points[2].position[0] = nan;
  test_support::WriteBinaryModel(directory.path(), bad_point);
  EXPECT_EQ(PoseModelReader::Run(directory.path()), nullptr);
}

TEST(PoseModelReader, MalformedTextReturnsNull) {
  ScopedTempDirectory directory;
  const TestModel model = MakeReferenceModel();
  const std::string cameras = test_support::EncodeCamerasText(model.cameras);
  const std::string images = test_support::EncodeImagesText(model.images);
  const std::string points = test_support::EncodePointsText(model.points);
  test_support::WriteTextModel(directory.path(), model);
  ASSERT_NE(PoseModelReader::Run(directory.path()), nullptr);

  const std::vector<std::pair<std::string, std::string>> corruptions = {
      {"cameras.txt", cameras + "5 PINHOLE 640 480 1 2 3\n"},
      {"cameras.txt", cameras + "5 PINHOLE 640 480 1 2 3 abc\n"},
      {"cameras.txt", cameras + "-5 PINHOLE 640 480 1 2 3 4\n"},
      {"cameras.txt", cameras + "5 PINHOLE 640\n"},
      {"images.txt", images + "40 1 0 0 0 0 0 0 7 last.png\n"},
      {"images.txt", images + "40 1 0 0 0 0 0 0 7 last.png\n1 2\n"},
      {"images.txt", images + "40 1 0 0 0 nan 0 0 7 last.png\n\n"},
      {"images.txt", images + "40 1 0 0 0 0 0 0 7\n\n"},
      {"points3D.txt", points + "50 1 2 3 4 5 6 0.5 1\n"},
      {"points3D.txt", points + "50 1 2 3 256 5 6 0.5\n"},
      {"points3D.txt", points + "50 1 2 3 4 5 6\n"},
      {"points3D.txt", points + "50 1 2 3x 4 5 6 0.5\n"},
  };
  for (const auto& corruption : corruptions) {
    test_support::WriteTextModel(directory.path(), model);
    test_support::WriteFile(directory.path() / corruption.first, corruption.second);
    EXPECT_EQ(PoseModelReader::Run(directory.path()), nullptr)
        << corruption.first << ": " << corruption.second;
  }
}

TEST(PoseModelReader, TextImageNamesMayContainSpacesAndBlankObservationLines) {
  ScopedTempDirectory directory;
  TestModel model = MakeReferenceModel();
  model.images[1].name = "folder with spaces/frame 4.jpg";
  test_support::WriteTextModel(directory.path(), model);
  test_support::WriteFile(
      directory.path() / "cameras.txt",
      "\n# comment\n   \n" + test_support::EncodeCamerasText(model.cameras) + "\r\n");
  const std::shared_ptr<domain::frame::SparseModel> read = PoseModelReader::Run(directory.path());
  ASSERT_NE(read, nullptr);
  ASSERT_EQ(read->images().size(), 3u);
  EXPECT_EQ(read->images()[1].name(), "folder with spaces/frame 4.jpg");
  EXPECT_EQ(read->images()[2].name(), "frame_5.jpg");
}

TEST(PoseModelReader, KeepsSkippedCameraModelsAndImageRecordsInBothFormats) {
  for (const auto& is_binary : {true, false}) {
    const ScopedTempDirectory directory;
    WriteModel(directory.path(), ModelWithAnUnsupportedCamera(), is_binary);
    const std::shared_ptr<domain::frame::SparseModel> model =
        PoseModelReader::Run(directory.path());
    ASSERT_NE(model, nullptr) << is_binary;
    EXPECT_EQ(model->skipped_camera_ids(), std::vector<std::uint32_t>{2});
    ASSERT_EQ(model->skipped_camera_models().count(2), 1u);
    EXPECT_EQ(model->skipped_camera_models().at(2), "THIN_PRISM_FISHEYE");
    ASSERT_EQ(model->skipped_images().size(), 1u);
    EXPECT_EQ(model->skipped_images()[0].name(), "dropped.png");
    EXPECT_EQ(model->skipped_images()[0].camera_id(), 2u);
    ASSERT_EQ(model->images().size(), 1u);
    EXPECT_EQ(model->images()[0].name(), "kept.png");
  }
}

}  // namespace phase::core::io
