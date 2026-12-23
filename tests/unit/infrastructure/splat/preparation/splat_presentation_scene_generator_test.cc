#include "infrastructure/splat/preparation/splat_presentation_scene_generator.h"

#include <gtest/gtest.h>

#include <stdexcept>

#include "domain/splat/gaussian_set.h"
#include "infrastructure/splat/splat_test_support.h"
#include "test_support/splat_scene_fixture.h"

namespace phase::infrastructure::splat {

TEST(SplatPresentationSceneGenerator, SplitsIntoContiguousNearEqualParts) {
  const domain::frame::PinholeCamera camera = test_support::MakeCamera(32, 24, 30.0f);
  const domain::splat::GaussianSet gaussians =
      test_support::GenerateOverlappingScene(camera, 23, 2, 3u);
  const int count = static_cast<int>(gaussians.size());
  const SplatPresentationScene scene = SplatPresentationSceneGenerator::Run(gaussians, 4);

  ASSERT_EQ(scene.parts().size(), 4u);
  EXPECT_EQ(scene.gaussian_count(), count);
  int expected_first = 0;
  for (std::size_t part = 0; part < scene.parts().size(); ++part) {
    const domain::splat::GaussianSet& slice = scene.parts()[part];
    ASSERT_TRUE(slice.IsValid());
    EXPECT_EQ(slice.sh_degree(), gaussians.sh_degree());
    EXPECT_EQ(scene.first_indices()[part], expected_first);
    const int size = static_cast<int>(slice.size());
    EXPECT_TRUE(size == count / 4 || size == count / 4 + 1);
    for (int row = 0; row < size; ++row) {
      const int source = expected_first + row;
      EXPECT_TRUE(slice.positions().row(row).isApprox(gaussians.positions().row(source)) ||
                  !gaussians.positions().row(source).allFinite());
      EXPECT_EQ(slice.sh_coefficients().row(row), gaussians.sh_coefficients().row(source));
      EXPECT_EQ(slice.logit_opacities()(row), gaussians.logit_opacities()(source));
    }
    expected_first += size;
  }
  EXPECT_EQ(expected_first, count);
}

TEST(SplatPresentationSceneGenerator, CapsPartCountAndKeepsOneEmptyPart) {
  const domain::frame::PinholeCamera camera = test_support::MakeCamera(32, 24, 30.0f);
  const domain::splat::GaussianSet tiny_set =
      test_support::GenerateOverlappingScene(camera, 1, 0, 1u);
  EXPECT_EQ(SplatPresentationSceneGenerator::Run(tiny_set, 16).parts().size(),
            static_cast<std::size_t>(tiny_set.size()));

  const SplatPresentationScene empty =
      SplatPresentationSceneGenerator::Run(test_support::MakeEmptySet(1), 8);
  ASSERT_EQ(empty.parts().size(), 1u);
  EXPECT_EQ(empty.parts().front().size(), 0);
  EXPECT_TRUE(empty.parts().front().IsValid());
}

TEST(SplatPresentationSceneGenerator, RejectsInvalidInput) {
  domain::splat::GaussianSet broken = test_support::MakeEmptySet(1);
  broken.positions().resize(2, 3);
  EXPECT_THROW(SplatPresentationSceneGenerator::Run(broken, 2), std::invalid_argument);
  EXPECT_THROW(SplatPresentationSceneGenerator::Run(test_support::MakeEmptySet(1), 0),
               std::invalid_argument);
}

struct PartCountLimits {
  static constexpr int kGaussiansPerPart_ = 4096;
  static constexpr int kMaxParts_ = 16;
  static constexpr int kManyThreads_ = 64;
  static constexpr int kSceneGaussians_ = 9000;
};

TEST(SplatPresentationSceneGeneratorTest, SmallSetsStayInOnePart) {
  EXPECT_EQ(SplatPresentationSceneGenerator::PartCount(0, PartCountLimits::kManyThreads_), 1);
  EXPECT_EQ(SplatPresentationSceneGenerator::PartCount(PartCountLimits::kGaussiansPerPart_ - 1,
                                                       PartCountLimits::kManyThreads_),
            1);
}

TEST(SplatPresentationSceneGeneratorTest, SplitsByEveryFullPartOfGaussians) {
  EXPECT_EQ(SplatPresentationSceneGenerator::PartCount(3 * PartCountLimits::kGaussiansPerPart_,
                                                       PartCountLimits::kManyThreads_),
            3);
}

TEST(SplatPresentationSceneGeneratorTest, NeverSplitsBeyondTheHardwareThreads) {
  EXPECT_EQ(SplatPresentationSceneGenerator::PartCount(8 * PartCountLimits::kGaussiansPerPart_, 2),
            2);
  EXPECT_EQ(SplatPresentationSceneGenerator::PartCount(8 * PartCountLimits::kGaussiansPerPart_, 0),
            1);
}

TEST(SplatPresentationSceneGeneratorTest, NeverSplitsBeyondTheMaximumPartNumber) {
  EXPECT_EQ(SplatPresentationSceneGenerator::PartCount(100 * PartCountLimits::kGaussiansPerPart_,
                                                       PartCountLimits::kManyThreads_),
            PartCountLimits::kMaxParts_);
}

TEST(SplatPresentationSceneGeneratorTest, KeepsEveryRow) {
  const domain::splat::GaussianSet gaussians =
      phase::test_support::SplatSceneFixture::Run(3u, PartCountLimits::kSceneGaussians_);
  const SplatPresentationScene scene = SplatPresentationSceneGenerator::Run(gaussians);
  EXPECT_EQ(scene.gaussian_count(), PartCountLimits::kSceneGaussians_);
  int rows = 0;
  for (const auto& part : scene.parts()) {
    rows += static_cast<int>(part.size());
  }
  EXPECT_EQ(rows, PartCountLimits::kSceneGaussians_);
  EXPECT_GE(scene.parts().size(), 1u);
  EXPECT_LE(scene.parts().size(), static_cast<std::size_t>(PartCountLimits::kMaxParts_));
}

}  // namespace phase::infrastructure::splat
