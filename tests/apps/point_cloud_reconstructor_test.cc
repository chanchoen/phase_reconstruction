#include "phase/point_cloud_reconstructor.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <memory>
#include <stdexcept>
#include <stop_token>
#include <string>
#include <utility>
#include <vector>

#include "infrastructure/depth/depth_anything_test_support.h"
#include "test_support/scoped_temp_directory.h"

namespace phase {

class RecordingObserver final : public PointCloudReconstructionObserver {
 public:
  void OnProgress(PointCloudReconstructionStage, float) override {}
  void OnUnreadablePhotos(std::size_t count, std::size_t total) override {
    unreadable = {count, total};
  }
  void OnRegisteredImages(std::size_t, std::size_t) override {}

  std::pair<std::size_t, std::size_t> unreadable = {0, 0};
};

class PointCloudReconstructorTest : public ::testing::Test {
 protected:
  void WriteDepthModel() const {
    const std::filesystem::path folder = directory_.path() / "models" / "depth_anything";
    std::filesystem::create_directories(folder);
    infrastructure::depth::test_support::WriteStubExport(folder);
  }

  std::string PhotoFailure(const std::vector<std::filesystem::path>& paths) {
    try {
      reconstructor_.RunWithPhotos(paths, observer_, {});
    } catch (const std::runtime_error& error) {
      return error.what();
    }
    return {};
  }

  const test_support::ScopedTempDirectory directory_;
  const PointCloudReconstructor reconstructor_{directory_.path() / "models"};
  RecordingObserver observer_;
};

TEST_F(PointCloudReconstructorTest, RefusesToStartWithoutTheDepthModel) {
  EXPECT_NE(PhotoFailure({directory_.WriteText("a.jpg", "no image")}).find("is missing or damaged"),
            std::string::npos);
  EXPECT_EQ(observer_.unreadable.second, 0u);
}

TEST_F(PointCloudReconstructorTest, LeavesOutUnreadablePhotosAndCountsThem) {
  WriteDepthModel();
  EXPECT_EQ(PhotoFailure({directory_.WriteText("a.jpg", "no image"),
                          directory_.WriteText("b.jpg", "no image"),
                          directory_.path() / "gone" / "c.jpg"}),
            "Structure from motion needs at least two images.");
  EXPECT_EQ(observer_.unreadable, std::make_pair(std::size_t{3}, std::size_t{3}));
}

TEST_F(PointCloudReconstructorTest, GivesNothingWhenStopped) {
  WriteDepthModel();
  std::stop_source stop;
  stop.request_stop();
  EXPECT_EQ(reconstructor_.RunWithPhotos({directory_.WriteText("a.jpg", "no image")}, observer_,
                                         stop.get_token()),
            nullptr);
}

TEST_F(PointCloudReconstructorTest, RefusesAFileThatIsNotAVideo) {
  WriteDepthModel();
  EXPECT_THROW(
      reconstructor_.RunWithVideo(directory_.WriteText("a.mp4", "no video"), observer_, {}),
      std::runtime_error);
  EXPECT_THROW(reconstructor_.RunWithVideo(directory_.path() / "gone.mp4", observer_, {}),
               std::runtime_error);
}

}  // namespace phase
