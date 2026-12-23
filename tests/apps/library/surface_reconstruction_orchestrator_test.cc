#include "apps/library/surface_reconstruction_orchestrator.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>
#include <stop_token>
#include <string>
#include <utility>
#include <vector>

#include "test_support/fake_image_feature_extractor.h"
#include "test_support/fake_image_feature_matcher.h"
#include "test_support/fake_sparse_mapper.h"
#include "test_support/fixed_depth_estimator.h"
#include "tests/apps/library/point_cloud_reconstruction_test_support.h"

namespace phase::apps::library {

class SurfaceReconstructionOrchestratorTest : public ::testing::Test {
 protected:
  SurfaceReconstructionOrchestratorTest() {
    ports_.set_feature_extractor(
        std::make_shared<phase::test_support::FakeImageFeatureExtractor>());
    ports_.set_feature_matcher(std::make_shared<phase::test_support::FakeImageFeatureMatcher>());
    ports_.set_sparse_mapper(std::make_shared<phase::test_support::FakeSparseMapper>());
  }

  std::string FailureOf(const ImageSequence& images) {
    try {
      SurfaceReconstructionOrchestrator::Run(ports_, depth_estimator_factory_, images, observer_,
                                             {});
    } catch (const std::runtime_error& error) {
      return error.what();
    }
    return std::string();
  }

  static std::optional<DecodedImage> DecodeSmallImage(std::size_t) {
    return test_support::MakeGrayImage(32, 16);
  }

  StructureFromMotionPorts ports_;
  phase::test_support::FixedDepthEstimatorFactory depth_estimator_factory_{nullptr, "no model"};
  test_support::RecordingObserver observer_;
};

TEST_F(SurfaceReconstructionOrchestratorTest, CountsTheImagesThatCannotBeDecoded) {
  const test_support::FakeImageSequence images(
      {"a", "b", "c"}, [](std::size_t index) -> std::optional<DecodedImage> {
        if (index == 2) {
          return test_support::MakeGrayImage(32, 16);
        }
        return std::nullopt;
      });
  EXPECT_EQ(FailureOf(images), "Structure from motion needs at least two images.");
  EXPECT_EQ(observer_.undecodable(), std::make_pair(std::size_t{2}, std::size_t{3}));
  ASSERT_FALSE(observer_.stages().empty());
  EXPECT_EQ(observer_.stages().front(), ReconstructionStage::kDecodeImages);
}

TEST_F(SurfaceReconstructionOrchestratorTest, NeedsAtLeastTwoImages) {
  for (const std::size_t count : {std::size_t{0}, std::size_t{1}}) {
    const test_support::FakeImageSequence images(std::vector<std::string>(count, "a"),
                                                 DecodeSmallImage);
    EXPECT_EQ(FailureOf(images), "Structure from motion needs at least two images.");
  }
  EXPECT_EQ(observer_.undecodable().second, 0u);
}

TEST_F(SurfaceReconstructionOrchestratorTest, GivesNothingAndDecodesNothingWhenStopped) {
  std::stop_source stop;
  stop.request_stop();
  const test_support::FakeImageSequence images({"a", "b"}, DecodeSmallImage);
  EXPECT_FALSE(SurfaceReconstructionOrchestrator::Run(ports_, depth_estimator_factory_, images,
                                                      observer_, stop.get_token())
                   .has_value());
  EXPECT_EQ(images.decode_count(), 0u);
}

}  // namespace phase::apps::library
