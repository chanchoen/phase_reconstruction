#include "apps/library/gaussian_splat_reconstruction_orchestrator.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>
#include <stop_token>
#include <string>

#include "core/ports/reconstruction/splat_rasterizer_backend.h"
#include "test_support/fake_image_feature_extractor.h"
#include "test_support/fake_image_feature_matcher.h"
#include "test_support/fake_sparse_mapper.h"
#include "test_support/fixed_depth_estimator.h"
#include "tests/apps/library/point_cloud_reconstruction_test_support.h"

namespace phase::apps::library {

class CountingSplatRasterizerFactory final : public core::ports::SplatRasterizerFactory {
 public:
  std::shared_ptr<core::ports::SplatRasterizerBackend> Create() override {
    ++create_count_;
    return nullptr;
  }

  int create_count() const { return create_count_; }

 private:
  int create_count_ = 0;
};

class GaussianSplatReconstructionOrchestratorTest : public ::testing::Test {
 protected:
  GaussianSplatReconstructionOrchestratorTest() {
    ports_.set_feature_extractor(
        std::make_shared<phase::test_support::FakeImageFeatureExtractor>());
    ports_.set_feature_matcher(std::make_shared<phase::test_support::FakeImageFeatureMatcher>());
    ports_.set_sparse_mapper(std::make_shared<phase::test_support::FakeSparseMapper>());
  }

  static std::optional<DecodedImage> DecodeSmallImage(std::size_t) {
    return test_support::MakeGrayImage(32, 16);
  }

  StructureFromMotionPorts ports_;
  phase::test_support::FixedDepthEstimatorFactory depth_estimator_factory_{nullptr, "no model"};
  CountingSplatRasterizerFactory rasterizer_factory_;
  test_support::RecordingObserver observer_;
};

TEST_F(GaussianSplatReconstructionOrchestratorTest, MakesNoRasterizerBeforeTheSurfaceIsThere) {
  const test_support::FakeImageSequence images({"a"}, DecodeSmallImage);
  std::string failure;
  try {
    GaussianSplatReconstructionOrchestrator::Run(
        ports_, depth_estimator_factory_, rasterizer_factory_, GaussianSplatQuality::kDraft,
        GaussianSplatReconstructor::kDefaultIterationsPerImage_, images, ImageOrder::kInSequence,
        observer_, {});
  } catch (const std::runtime_error& error) {
    failure = error.what();
  }
  EXPECT_EQ(failure, "Structure from motion needs at least two images.");
  EXPECT_EQ(rasterizer_factory_.create_count(), 0);
}

TEST_F(GaussianSplatReconstructionOrchestratorTest, GivesNothingWhenStopped) {
  std::stop_source stop;
  stop.request_stop();
  const test_support::FakeImageSequence images({"a", "b"}, DecodeSmallImage);
  EXPECT_EQ(
      GaussianSplatReconstructionOrchestrator::Run(
          ports_, depth_estimator_factory_, rasterizer_factory_, GaussianSplatQuality::kStandard,
          GaussianSplatReconstructor::kDefaultIterationsPerImage_, images, ImageOrder::kAnyOrder,
          observer_, stop.get_token()),
      nullptr);
  EXPECT_EQ(images.decode_count(), 0u);
  EXPECT_EQ(rasterizer_factory_.create_count(), 0);
}

}  // namespace phase::apps::library
