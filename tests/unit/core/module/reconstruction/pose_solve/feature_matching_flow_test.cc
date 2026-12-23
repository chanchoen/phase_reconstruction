#include "core/module/reconstruction/pose_solve/feature_matching_flow.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <memory>
#include <set>
#include <stop_token>
#include <string>
#include <utility>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/io/image/image_writer.h"
#include "core/ports/common/null_progress_reporter.h"
#include "domain/frame/rgb_image.h"
#include "domain/frame/stored_image_size_policy.h"
#include "test_support/fake_image_feature_extractor.h"
#include "test_support/fake_image_feature_matcher.h"
#include "test_support/recording_progress_reporter.h"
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

using domain::sfm::SfmCameraModel;
using domain::sfm::SfmMatcher;
using phase::test_support::FakeImageFeatureExtractor;
using phase::test_support::FakeImageFeatureMatcher;
using phase::test_support::RecordingProgressReporter;
using phase::test_support::ScopedTempDirectory;

static std::vector<std::string> WriteImages(const std::filesystem::path& directory,
                                            std::size_t count, int width, int height) {
  std::filesystem::create_directories(directory);
  domain::frame::RgbImage image;
  image.set_width(width);
  image.set_height(height);
  image.pixels().assign(static_cast<std::size_t>(width * height * 3), 100);
  std::vector<std::string> names;
  for (std::size_t index = 0; index < count; ++index) {
    names.push_back("image_" + std::to_string(100 + index) + ".png");
    EXPECT_TRUE(io::ImageWriter::Run(image, directory / names.back()));
  }
  return names;
}

static FeatureMatchingResult RunFlow(const std::filesystem::path& image_root,
                                     const std::vector<std::string>& names,
                                     const FeatureMatchingOptions& options,
                                     std::stop_token stop_token = {}) {
  FakeImageFeatureExtractor extractor;
  FakeImageFeatureMatcher matcher;
  return FeatureMatchingFlow::Run(ImagesIn(image_root), names, options, extractor, matcher,
                                  std::make_shared<ports::NullProgressReporter>(), stop_token);
}

class VerificationStoppingProgressReporter final : public ports::ProgressReporter {
 public:
  explicit VerificationStoppingProgressReporter(std::stop_source stop_source)
      : stop_source_(std::move(stop_source)) {}

  void Report(float fraction) override {
    if (fraction > kVerificationFraction_) {
      stop_source_.request_stop();
    }
  }

  static constexpr float kVerificationFraction_ = 0.81f;

 private:
  std::stop_source stop_source_;
};

static std::set<std::pair<std::size_t, std::size_t>> PairsOf(const domain::sfm::ViewGraph& graph) {
  std::set<std::pair<std::size_t, std::size_t>> pairs;
  for (const auto& pair : graph.pairs()) {
    pairs.emplace(pair.first_image(), pair.second_image());
  }
  return pairs;
}

TEST(FeatureMatchingFlowTest, PairsSequentialImagesWithinTheOverlapAndAtPowersOfTwo) {
  const ScopedTempDirectory root;
  const std::vector<std::string> names = WriteImages(root.path(), 12, 32, 24);
  FeatureMatchingOptions options;
  options.set_matcher(SfmMatcher::kSequential);
  options.set_sequential_overlap(3);
  const FeatureMatchingResult result = RunFlow(root.path(), names, options);

  ASSERT_EQ(result.failure(), FeatureMatchingFailure::kNone);
  const std::set<std::pair<std::size_t, std::size_t>> pairs = PairsOf(result.graph());
  EXPECT_EQ(pairs.size(), result.graph().pairs().size());
  EXPECT_EQ(pairs.count({0, 1}), 1u);
  EXPECT_EQ(pairs.count({0, 2}), 1u);
  EXPECT_EQ(pairs.count({0, 3}), 1u);
  EXPECT_EQ(pairs.count({0, 4}), 1u);
  EXPECT_EQ(pairs.count({0, 5}), 0u);
  EXPECT_EQ(pairs.count({0, 8}), 0u);
  EXPECT_EQ(pairs.count({10, 11}), 1u);
  EXPECT_EQ(pairs.size(), 11u + 10u + 9u + 8u);
  EXPECT_TRUE(result.uses_loop_detection());
}

TEST(FeatureMatchingFlowTest, PairsEveryImageWithEveryOtherWhenExhaustive) {
  const ScopedTempDirectory root;
  const std::vector<std::string> names = WriteImages(root.path(), 6, 32, 24);
  FeatureMatchingOptions options;
  options.set_matcher(SfmMatcher::kExhaustive);
  const FeatureMatchingResult result = RunFlow(root.path(), names, options);

  ASSERT_EQ(result.failure(), FeatureMatchingFailure::kNone);
  EXPECT_EQ(PairsOf(result.graph()).size(), 15u);
  ASSERT_EQ(result.stage_seconds().size(), 4u);
  EXPECT_EQ(result.stage_seconds()[0].first, "feature extraction");
  EXPECT_EQ(result.stage_seconds()[1].first, "pair selection");
  EXPECT_EQ(result.stage_seconds()[3].first, "geometric verification");
  EXPECT_FALSE(result.uses_loop_detection());
}

TEST(FeatureMatchingFlowTest, DescribesTheImagesAndOneSharedCamera) {
  const ScopedTempDirectory root;
  const std::vector<std::string> names = WriteImages(root.path(), 3, 40, 20);
  const FeatureMatchingResult result = RunFlow(root.path(), names, FeatureMatchingOptions());

  ASSERT_EQ(result.failure(), FeatureMatchingFailure::kNone);
  const domain::sfm::ViewGraph& graph = result.graph();
  ASSERT_EQ(graph.cameras().size(), 1u);
  ASSERT_EQ(graph.camera_has_prior_focal_length().size(), 1u);
  EXPECT_EQ(graph.camera_has_prior_focal_length()[0], 0);
  EXPECT_EQ(graph.cameras()[0].model(), domain::frame::SparseCameraModel::kSimpleRadial);
  EXPECT_EQ(graph.cameras()[0].width(), 40u);
  EXPECT_EQ(graph.cameras()[0].height(), 20u);
  EXPECT_EQ(graph.cameras()[0].params(), (std::vector<double>{48.0, 20.0, 10.0, 0.0}));
  ASSERT_EQ(graph.images().size(), 3u);
  EXPECT_EQ(graph.images()[2].name(), names[2]);
  EXPECT_EQ(graph.images()[2].image_id(), 3u);
  EXPECT_EQ(graph.images()[2].camera_index(), 0u);
  ASSERT_EQ(graph.images()[2].keypoints().rows(), 1);
  EXPECT_FLOAT_EQ(graph.images()[2].keypoints()(0, 0), 20.0f);
  EXPECT_FLOAT_EQ(graph.images()[2].keypoints()(0, 1), 10.0f);
  EXPECT_TRUE(graph.IsValid());
}

TEST(FeatureMatchingFlowTest, GivesEveryImageItsOwnCameraWhenAsked) {
  const ScopedTempDirectory root;
  std::vector<std::string> names = WriteImages(root.path() / "a", 2, 40, 20);
  WriteImages(root.path() / "b", 1, 30, 30);
  const std::vector<std::string> mixed = {"a/" + names[0], "a/" + names[1], "b/" + names[0]};
  FeatureMatchingOptions options;
  options.set_single_camera(false);
  options.set_camera_model(SfmCameraModel::kPinhole);
  const FeatureMatchingResult result = RunFlow(root.path(), mixed, options);

  ASSERT_EQ(result.failure(), FeatureMatchingFailure::kNone);
  ASSERT_EQ(result.graph().cameras().size(), 3u);
  EXPECT_EQ(result.graph().images()[2].camera_index(), 2u);
  EXPECT_EQ(result.graph().cameras()[2].width(), 30u);
  EXPECT_EQ(result.graph().cameras()[2].camera_id(), 3u);
  EXPECT_EQ(result.graph().cameras()[2].model(), domain::frame::SparseCameraModel::kPinhole);
  EXPECT_EQ(result.graph().cameras()[2].params(), (std::vector<double>{36.0, 36.0, 15.0, 15.0}));

  options.set_single_camera(true);
  const FeatureMatchingResult mismatched = RunFlow(root.path(), mixed, options);
  EXPECT_EQ(mismatched.failure(), FeatureMatchingFailure::kImageSizeMismatch);
  EXPECT_EQ(mismatched.failure_path(), std::filesystem::path(mixed[2]));
}

TEST(FeatureMatchingFlowTest, ReturnsKeypointsInTheOriginalImageSizeAfterALimitedExtraction) {
  const ScopedTempDirectory root;
  const std::vector<std::string> names = WriteImages(root.path(), 2, 200, 100);
  FeatureMatchingOptions options;
  options.set_max_image_size(50);
  options.set_camera_model(SfmCameraModel::kOpencv);
  const FeatureMatchingResult result = RunFlow(root.path(), names, options);

  ASSERT_EQ(result.failure(), FeatureMatchingFailure::kNone);
  EXPECT_EQ(result.graph().cameras()[0].width(), 200u);
  EXPECT_EQ(result.graph().cameras()[0].params().size(), 8u);
  EXPECT_FLOAT_EQ(result.graph().images()[0].keypoints()(0, 0), 100.0f);
  EXPECT_FLOAT_EQ(result.graph().images()[0].keypoints()(0, 1), 50.0f);
}

TEST(FeatureMatchingFlowTest, NamesAnImageItCannotRead) {
  const ScopedTempDirectory root;
  const std::vector<std::string> names = WriteImages(root.path(), 3, 32, 24);
  std::ofstream(root.path() / names[2], std::ios::binary) << "broken";
  const FeatureMatchingResult result = RunFlow(root.path(), names, FeatureMatchingOptions());
  EXPECT_EQ(result.failure(), FeatureMatchingFailure::kUnreadableImage);
  EXPECT_EQ(result.failure_path(), std::filesystem::path(names[2]));
}

TEST(FeatureMatchingFlowTest, StopsWhenAsked) {
  const ScopedTempDirectory root;
  const std::vector<std::string> names = WriteImages(root.path(), 3, 32, 24);
  std::stop_source stop;
  stop.request_stop();
  const FeatureMatchingResult result =
      RunFlow(root.path(), names, FeatureMatchingOptions(), stop.get_token());
  EXPECT_TRUE(result.is_stopped());
  EXPECT_EQ(result.failure(), FeatureMatchingFailure::kNone);
}

TEST(FeatureMatchingFlowTest, ReportsProgressWhileItVerifiesThePairs) {
  const ScopedTempDirectory root;
  const std::vector<std::string> names = WriteImages(root.path(), 24, 32, 24);
  FeatureMatchingOptions options;
  options.set_matcher(SfmMatcher::kExhaustive);
  FakeImageFeatureExtractor extractor;
  FakeImageFeatureMatcher matcher;
  const std::shared_ptr<RecordingProgressReporter> progress =
      std::make_shared<RecordingProgressReporter>();
  const FeatureMatchingResult result = FeatureMatchingFlow::Run(
      ImagesIn(root.path()), names, options, extractor, matcher, progress, {});

  ASSERT_EQ(result.failure(), FeatureMatchingFailure::kNone);
  ASSERT_GT(result.graph().pairs().size(), FeatureMatchingFlow::kPairsPerVerification_);
  std::size_t verification_report_count = 0;
  for (const float fraction : progress->fractions()) {
    if (fraction > VerificationStoppingProgressReporter::kVerificationFraction_ &&
        fraction < 0.999f) {
      ++verification_report_count;
    }
  }
  EXPECT_GE(verification_report_count, 1u);
  EXPECT_FLOAT_EQ(progress->latest(), 1.0f);
}

TEST(FeatureMatchingFlowTest, StopsWhileItVerifiesThePairs) {
  const ScopedTempDirectory root;
  const std::vector<std::string> names = WriteImages(root.path(), 24, 32, 24);
  FeatureMatchingOptions options;
  options.set_matcher(SfmMatcher::kExhaustive);
  FakeImageFeatureExtractor extractor;
  FakeImageFeatureMatcher matcher;
  std::stop_source stop;
  const FeatureMatchingResult result = FeatureMatchingFlow::Run(
      ImagesIn(root.path()), names, options, extractor, matcher,
      std::make_shared<VerificationStoppingProgressReporter>(stop), stop.get_token());

  EXPECT_EQ(matcher.run_count, 1u);
  EXPECT_TRUE(result.is_stopped());
  EXPECT_EQ(result.failure(), FeatureMatchingFailure::kNone);
}

TEST(FeatureMatchingOptionsTest, KeepsTheFieldsItIsGiven) {
  FeatureMatchingOptions options;
  EXPECT_EQ(options.matcher(), SfmMatcher::kSequential);
  EXPECT_EQ(options.sequential_overlap(), 10);
  EXPECT_TRUE(options.single_camera());
  EXPECT_EQ(options.max_image_size(), domain::frame::StoredImageSizePolicy::kMaxLongSide_);
  options.set_matcher(SfmMatcher::kVocabTree);
  options.set_sequential_overlap(4);
  options.set_single_camera(false);
  options.set_camera_model(SfmCameraModel::kOpencv);
  options.set_max_image_size(0);
  EXPECT_EQ(options.matcher(), SfmMatcher::kVocabTree);
  EXPECT_EQ(options.sequential_overlap(), 4);
  EXPECT_FALSE(options.single_camera());
  EXPECT_EQ(options.camera_model(), SfmCameraModel::kOpencv);
  EXPECT_EQ(options.max_image_size(), 0);
}

TEST(FeatureMatchingResultTest, KeepsTheFieldsItIsGiven) {
  FeatureMatchingResult result;
  result.set_failure(FeatureMatchingFailure::kUnreadableImage);
  result.set_failure_path("a.png");
  result.set_stage_seconds({{"feature extraction", 1.0}});
  result.set_uses_loop_detection(true);
  result.set_is_stopped(true);
  domain::sfm::ViewGraph graph;
  graph.images().resize(2);
  result.set_graph(graph);
  EXPECT_EQ(result.failure(), FeatureMatchingFailure::kUnreadableImage);
  EXPECT_EQ(result.failure_path(), std::filesystem::path("a.png"));
  EXPECT_EQ(result.stage_seconds().size(), 1u);
  EXPECT_TRUE(result.uses_loop_detection());
  EXPECT_TRUE(result.is_stopped());
  EXPECT_EQ(result.graph().images().size(), 2u);
}

}  // namespace phase::core::module
