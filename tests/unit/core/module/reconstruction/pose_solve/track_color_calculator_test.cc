#include "core/module/reconstruction/pose_solve/track_color_calculator.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <memory>

#include "core/cache/view_image_cache.h"
#include "core/io/image/image_writer.h"
#include "domain/frame/rgb_image.h"
#include "test_support/scoped_temp_directory.h"
#include "test_support/stored_image_test_support.h"

namespace phase::core::module {

static SfmImages ImagesIn(const std::filesystem::path& image_root) {
  SfmImages images;
  images.set_view_image_cache(std::make_shared<cache::ViewImageCache>());
  images.set_stored_images(
      phase::test_support::StoreImageFolder(image_root, *images.view_image_cache()));
  return images;
}

using phase::test_support::ScopedTempDirectory;

static void WriteFlatImage(const std::filesystem::path& path, std::uint8_t red, std::uint8_t green,
                           std::uint8_t blue) {
  domain::frame::RgbImage image;
  image.set_width(8);
  image.set_height(6);
  for (int pixel = 0; pixel < 8 * 6; ++pixel) {
    image.pixels().insert(image.pixels().end(), {red, green, blue});
  }
  ASSERT_TRUE(io::ImageWriter::Run(image, path));
}

static domain::sfm::SfmReconstruction TwoImageReconstruction() {
  domain::sfm::SfmReconstruction reconstruction;
  reconstruction.set_image_names({"a.png", "b.png"});
  reconstruction.set_is_registered({1, 1});
  reconstruction.point_positions().setZero(2, 3);
  domain::sfm::TrackSet& tracks = reconstruction.tracks();
  tracks.set_image_indices({0, 1, 1});
  tracks.set_feature_indices({0, 0, 1});
  tracks.positions().resize(3, 2);
  tracks.positions() << 1.5f, 2.5f, 3.5f, 1.5f, 100.0f, 100.0f;
  tracks.set_track_offsets({0, 2, 3});
  return reconstruction;
}

TEST(TrackColorCalculatorTest, AveragesThePixelsUnderTheObservationsOfATrack) {
  const ScopedTempDirectory directory;
  WriteFlatImage(directory.path() / "a.png", 10, 20, 30);
  WriteFlatImage(directory.path() / "b.png", 30, 40, 50);

  const Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3> colors =
      TrackColorCalculator::Run(TwoImageReconstruction(), ImagesIn(directory.path()), {});

  ASSERT_EQ(colors.rows(), 2);
  EXPECT_EQ(colors(0, 0), 20);
  EXPECT_EQ(colors(0, 1), 30);
  EXPECT_EQ(colors(0, 2), 40);
  EXPECT_EQ(colors(1, 0), 30);
  EXPECT_EQ(colors(1, 2), 50);
}

TEST(TrackColorCalculatorTest, LeavesGrayWhereNoImageCanBeRead) {
  const ScopedTempDirectory directory;
  WriteFlatImage(directory.path() / "a.png", 10, 20, 30);

  const Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3> colors =
      TrackColorCalculator::Run(TwoImageReconstruction(), ImagesIn(directory.path()), {});

  EXPECT_EQ(colors(0, 0), 10);
  EXPECT_EQ(colors(1, 0), 128);
  EXPECT_EQ(colors(1, 1), 128);
}

TEST(TrackColorCalculatorTest, SkipsUnregisteredImages) {
  const ScopedTempDirectory directory;
  WriteFlatImage(directory.path() / "a.png", 10, 20, 30);
  WriteFlatImage(directory.path() / "b.png", 30, 40, 50);
  domain::sfm::SfmReconstruction reconstruction = TwoImageReconstruction();
  reconstruction.set_is_registered({1, 0});

  const Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3> colors =
      TrackColorCalculator::Run(reconstruction, ImagesIn(directory.path()), {});

  EXPECT_EQ(colors(0, 0), 10);
  EXPECT_EQ(colors(1, 0), 128);
}

}  // namespace phase::core::module
