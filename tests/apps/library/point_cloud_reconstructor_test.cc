#include "phase/point_cloud_reconstructor.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>

#include "infrastructure/depth/depth_anything_test_support.h"
#include "test_support/scoped_temp_directory.h"
#include "tests/apps/library/point_cloud_reconstruction_test_support.h"

namespace phase {

class PointCloudReconstructorTest : public ::testing::Test {
 protected:
  void WriteDepthModel() const {
    const std::filesystem::path folder = directory_.path() / "models" / "depth_anything";
    std::filesystem::create_directories(folder);
    infrastructure::depth::test_support::WriteStubExport(folder);
  }

  std::string FailureOf(const ImageSequence& images) {
    try {
      reconstructor_.Run(images, ImageOrder::kInSequence, observer_, {});
    } catch (const std::runtime_error& error) {
      return error.what();
    }
    return std::string();
  }

  static std::optional<DecodedImage> DecodeSmallImage(std::size_t) {
    return test_support::MakeGrayImage(32, 16);
  }

  const test_support::ScopedTempDirectory directory_;
  const PointCloudReconstructor reconstructor_{directory_.path() / "models"};
  test_support::RecordingObserver observer_;
};

TEST_F(PointCloudReconstructorTest, RefusesToStartWithoutTheDepthModel) {
  const test_support::FakeImageSequence images({"a.jpg", "b.jpg"}, DecodeSmallImage);
  EXPECT_NE(FailureOf(images).find("is missing or damaged"), std::string::npos);
  EXPECT_EQ(images.decode_count(), 0u);
}

TEST_F(PointCloudReconstructorTest, DecodesTheImagesOnceTheDepthModelIsThere) {
  WriteDepthModel();
  const test_support::FakeImageSequence images({"a.jpg"}, DecodeSmallImage);
  EXPECT_EQ(FailureOf(images), "Structure from motion needs at least two images.");
  EXPECT_EQ(images.decode_count(), 1u);
}

}  // namespace phase
