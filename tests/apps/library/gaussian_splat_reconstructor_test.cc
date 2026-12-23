#include "phase/gaussian_splat_reconstructor.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>

#include "test_support/scoped_temp_directory.h"
#include "tests/apps/library/point_cloud_reconstruction_test_support.h"

namespace phase {

TEST(GaussianSplatReconstructorTest, RefusesToStartWithoutTheDepthModel) {
  const test_support::ScopedTempDirectory directory;
  const GaussianSplatReconstructor reconstructor(directory.path() / "models");
  const test_support::FakeImageSequence images(
      {"a.jpg", "b.jpg"}, [](std::size_t) { return test_support::MakeGrayImage(32, 16); });
  test_support::RecordingObserver observer;
  std::string failure;
  try {
    reconstructor.Run(images, ImageOrder::kAnyOrder, GaussianSplatQuality::kDraft,
                      GaussianSplatReconstructor::kDefaultIterationsPerImage_, observer, {});
  } catch (const std::runtime_error& error) {
    failure = error.what();
  }
  EXPECT_NE(failure.find("is missing or damaged"), std::string::npos) << failure;
  EXPECT_EQ(images.decode_count(), 0u);
}

}  // namespace phase
