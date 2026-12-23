#include "core/module/reconstruction/pose_solve/pose_solve_with_sfm.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stop_token>
#include <string>
#include <utility>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/io/image/image_writer.h"
#include "core/io/path/relative_path_calculator.h"
#include "core/ports/common/null_progress_reporter.h"
#include "domain/frame/rgb_image.h"
#include "test_support/exif_jpeg_test_support.h"
#include "test_support/fake_image_feature_extractor.h"
#include "test_support/fake_image_feature_matcher.h"
#include "test_support/fake_sparse_mapper.h"
#include "test_support/scoped_temp_directory.h"
#include "test_support/stored_image_test_support.h"

namespace phase::core::module {

using domain::sfm::SfmCameraModel;
using domain::sfm::SfmMatcher;
using domain::sfm::SfmMatcherChoice;
using phase::test_support::FakeImageFeatureExtractor;
using phase::test_support::FakeImageFeatureMatcher;
using phase::test_support::FakeSparseMapper;
using phase::test_support::ScopedTempDirectory;

static constexpr int kImageWidth = 64;
static constexpr int kImageHeight = 48;

static std::vector<std::filesystem::path> FramePathsIn(const std::filesystem::path& directory,
                                                       std::size_t count) {
  std::vector<std::filesystem::path> paths;
  paths.reserve(count);
  for (std::size_t index = 0; index < count; ++index) {
    paths.push_back(directory / ("frame_" + std::to_string(index) + ".png"));
  }
  return paths;
}

static std::vector<std::filesystem::path> WriteFrames(const std::filesystem::path& directory,
                                                      std::size_t count) {
  std::filesystem::create_directories(directory);
  domain::frame::RgbImage image;
  image.set_width(kImageWidth);
  image.set_height(kImageHeight);
  image.pixels().assign(static_cast<std::size_t>(image.width() * image.height() * 3), 120);
  const std::vector<std::filesystem::path> frames = FramePathsIn(directory, count);
  for (const auto& frame : frames) {
    EXPECT_TRUE(io::ImageWriter::Run(image, frame));
  }
  return frames;
}

static PoseSolveWithSfmResult Solve(const std::filesystem::path& root,
                                    const std::vector<std::filesystem::path>& frames,
                                    const PoseSolveWithSfmOptions& solve_options,
                                    std::shared_ptr<FakeSparseMapper> mapper,
                                    std::stop_token stop_token = {}) {
  PoseSolveWithSfmOptions options = solve_options;
  if (options.view_image_cache() == nullptr) {
    options.set_view_image_cache(std::make_shared<cache::ViewImageCache>());
  }
  std::vector<std::string> names;
  phase::test_support::StoredImages stored;
  for (const auto& frame : frames) {
    const std::string name =
        io::RelativePathCalculator::Run(frame, root / "frames").value_or(std::string());
    names.push_back(name);
    std::shared_ptr<const domain::frame::ViewImageSource> source =
        phase::test_support::StoreImageFile(frame, *options.view_image_cache());
    if (source != nullptr) {
      stored[name] = std::move(source);
    }
  }
  options.set_stored_images(stored);
  return PoseSolveWithSfm::Run(names, options, std::make_shared<FakeImageFeatureExtractor>(),
                               std::make_shared<FakeImageFeatureMatcher>(), std::move(mapper),
                               std::make_shared<ports::NullProgressReporter>(), stop_token);
}

static PoseSolveWithSfmResult SolveThreeFrames(SfmMatcherChoice matcher,
                                               std::size_t unregistered_count) {
  const ScopedTempDirectory root;
  PoseSolveWithSfmOptions options;
  options.set_matcher(matcher);
  const std::shared_ptr<FakeSparseMapper> mapper = std::make_shared<FakeSparseMapper>();
  mapper->unregistered = unregistered_count;
  return Solve(root.path(), WriteFrames(root.path() / "frames", 3), options, mapper);
}

static PoseSolveWithSfmResult SolveThreeFramesWith(std::shared_ptr<FakeSparseMapper> mapper) {
  const ScopedTempDirectory root;
  return Solve(root.path(), WriteFrames(root.path() / "frames", 3), PoseSolveWithSfmOptions(),
               std::move(mapper));
}

TEST(PoseSolveWithSfmTest, NeedsItsSolvers) {
  const std::vector<std::string> frames = {"frame_0.png", "frame_1.png"};
  const std::shared_ptr<FakeImageFeatureExtractor> extractor =
      std::make_shared<FakeImageFeatureExtractor>();
  const std::shared_ptr<FakeImageFeatureMatcher> matcher =
      std::make_shared<FakeImageFeatureMatcher>();
  const std::shared_ptr<FakeSparseMapper> mapper = std::make_shared<FakeSparseMapper>();
  const std::shared_ptr<ports::NullProgressReporter> progress =
      std::make_shared<ports::NullProgressReporter>();
  const PoseSolveWithSfmOptions options;
  EXPECT_EQ(PoseSolveWithSfm::Run(frames, options, nullptr, matcher, mapper, progress).failure(),
            PoseSolveWithSfmFailure::kMissingSolver);
  EXPECT_EQ(PoseSolveWithSfm::Run(frames, options, extractor, nullptr, mapper, progress).failure(),
            PoseSolveWithSfmFailure::kMissingSolver);
  EXPECT_EQ(PoseSolveWithSfm::Run(frames, options, extractor, matcher, nullptr, progress).failure(),
            PoseSolveWithSfmFailure::kMissingSolver);
}

TEST(PoseSolveWithSfmTest, RejectsTooFewImagesAndOptionsOutOfRange) {
  const ScopedTempDirectory root;
  EXPECT_EQ(Solve(root.path(), FramePathsIn(root.path() / "frames", 1), PoseSolveWithSfmOptions(),
                  std::make_shared<FakeSparseMapper>())
                .failure(),
            PoseSolveWithSfmFailure::kTooFewImages);
  PoseSolveWithSfmOptions options;
  options.set_sequential_overlap(0);
  EXPECT_EQ(Solve(root.path(), FramePathsIn(root.path() / "frames", 2), options,
                  std::make_shared<FakeSparseMapper>())
                .failure(),
            PoseSolveWithSfmFailure::kInvalidOptions);
  options.set_sequential_overlap(3);
  options.set_max_feature_image_size(-1);
  EXPECT_EQ(Solve(root.path(), FramePathsIn(root.path() / "frames", 2), options,
                  std::make_shared<FakeSparseMapper>())
                .failure(),
            PoseSolveWithSfmFailure::kInvalidOptions);
}

TEST(PoseSolveWithSfmTest, HandsTheImagesAndCameraModelToTheMapper) {
  const ScopedTempDirectory root;
  std::filesystem::create_directories(root.path() / "frames" / "sub");
  const std::vector<std::filesystem::path> frames = {root.path() / "frames" / "sub" / "a.png",
                                                     root.path() / "frames" / "b.png"};
  domain::frame::RgbImage image;
  image.set_width(kImageWidth);
  image.set_height(kImageHeight);
  image.pixels().assign(kImageWidth * kImageHeight * 3, 90);
  for (const auto& frame : frames) {
    ASSERT_TRUE(io::ImageWriter::Run(image, frame));
  }
  PoseSolveWithSfmOptions options;
  options.set_camera_model(SfmCameraModel::kOpencv);
  const std::shared_ptr<FakeSparseMapper> mapper = std::make_shared<FakeSparseMapper>();
  const PoseSolveWithSfmResult result = Solve(root.path(), frames, options, mapper);

  ASSERT_EQ(result.failure(), PoseSolveWithSfmFailure::kNone);
  EXPECT_EQ(mapper->run_count(), 1u);
  EXPECT_EQ(mapper->ImageNames(), (std::vector<std::string>{"sub/a.png", "b.png"}));
  ASSERT_EQ(mapper->graph().cameras().size(), 1u);
  EXPECT_EQ(mapper->graph().cameras()[0].model(), domain::frame::SparseCameraModel::kOpencv);
  EXPECT_EQ(mapper->graph().pairs().size(), 1u);
  EXPECT_TRUE(mapper->model_directory().empty()) << "the model stays in memory";
  EXPECT_EQ(result.matcher(), SfmMatcher::kSequential);
  EXPECT_EQ(result.loaded().views().size(), 2u);
}

static SfmMatcher RequestedMatcher(SfmMatcherChoice choice, std::size_t image_count) {
  const ScopedTempDirectory root;
  PoseSolveWithSfmOptions options;
  options.set_matcher(choice);
  return Solve(root.path(), FramePathsIn(root.path() / "frames", image_count), options,
               std::make_shared<FakeSparseMapper>())
      .matcher();
}

TEST(PoseSolveWithSfmTest, AutoMatchesSequentiallyAtAnyImageCount) {
  EXPECT_EQ(RequestedMatcher(SfmMatcherChoice::kAuto, 2), SfmMatcher::kSequential);
  EXPECT_EQ(RequestedMatcher(SfmMatcherChoice::kAuto, 300), SfmMatcher::kSequential);
  EXPECT_EQ(RequestedMatcher(SfmMatcherChoice::kAuto, 301), SfmMatcher::kSequential);
}

TEST(PoseSolveWithSfmTest, AChosenMatcherDoesNotDependOnTheImageCount) {
  EXPECT_EQ(RequestedMatcher(SfmMatcherChoice::kExhaustive, 301), SfmMatcher::kExhaustive);
  EXPECT_EQ(RequestedMatcher(SfmMatcherChoice::kSequential, 2), SfmMatcher::kSequential);
  EXPECT_EQ(RequestedMatcher(SfmMatcherChoice::kVocabTree, 2), SfmMatcher::kVocabTree);
}

TEST(PoseSolveWithSfmTest, AddsTheMappingTimeAfterTheFeatureStages) {
  domain::sfm::SparseMappingResult mapped;
  mapped.set_stage_seconds({{"tracks", 0.5}, {"bundle adjustment", 1.5}});
  const std::shared_ptr<FakeSparseMapper> mapper = std::make_shared<FakeSparseMapper>(mapped);

  const PoseSolveWithSfmResult result = SolveThreeFramesWith(mapper);

  ASSERT_EQ(result.failure(), PoseSolveWithSfmFailure::kNone);
  EXPECT_EQ(mapper->run_count(), 1u);
  ASSERT_EQ(result.stage_seconds().size(), 6u);
  EXPECT_EQ(result.stage_seconds()[0].first, "feature extraction");
  EXPECT_EQ(result.stage_seconds()[1].first, "pair selection");
  EXPECT_EQ(result.stage_seconds()[2].first, "feature matching");
  EXPECT_EQ(result.stage_seconds()[3].first, "geometric verification");
  EXPECT_EQ(result.stage_seconds()[4].first, "mapping");
  EXPECT_DOUBLE_EQ(result.stage_seconds()[4].second, 2.0);
  EXPECT_EQ(result.stage_seconds()[5].first, "point colors");
  EXPECT_GE(result.sfm_seconds(), 2.0);
}

TEST(PoseSolveWithSfmTest, SolvingAgainRunsTheSolversAgainAndWritesNoSolveFiles) {
  const ScopedTempDirectory root;
  const std::vector<std::filesystem::path> frames = WriteFrames(root.path() / "frames", 3);
  const std::shared_ptr<FakeSparseMapper> mapper = std::make_shared<FakeSparseMapper>();
  ASSERT_EQ(Solve(root.path(), frames, PoseSolveWithSfmOptions(), mapper).failure(),
            PoseSolveWithSfmFailure::kNone);
  const PoseSolveWithSfmResult again =
      Solve(root.path(), frames, PoseSolveWithSfmOptions(), mapper);

  ASSERT_EQ(again.failure(), PoseSolveWithSfmFailure::kNone);
  EXPECT_EQ(mapper->run_count(), 2u);
  EXPECT_EQ(again.loaded().views().size(), 3u);
  EXPECT_FALSE(std::filesystem::exists(root.path() / "work" / "sfm"));
}

TEST(PoseSolveWithSfmTest, ReadsRotatedPhotosUprightInMemoryWithoutCopies) {
  const ScopedTempDirectory root;
  std::filesystem::create_directories(root.path() / "frames");
  std::vector<std::filesystem::path> frames;
  for (int index = 0; index < 3; ++index) {
    frames.push_back(root.path() / "frames" / ("portrait_" + std::to_string(index) + ".jpg"));
    ASSERT_TRUE(phase::test_support::WriteExifTaggedJpeg(frames.back(), 16, 8, 6));
  }
  const std::shared_ptr<FakeSparseMapper> mapper = std::make_shared<FakeSparseMapper>();
  PoseSolveWithSfmOptions options;
  options.set_view_image_cache(std::make_shared<cache::ViewImageCache>());
  const PoseSolveWithSfmResult result = Solve(root.path(), frames, options, mapper);

  ASSERT_EQ(result.failure(), PoseSolveWithSfmFailure::kNone);
  EXPECT_EQ(result.oriented_image_count(), 3u);
  ASSERT_EQ(mapper->graph().cameras().size(), 1u);
  EXPECT_EQ(mapper->graph().cameras()[0].width(), 8u);
  EXPECT_EQ(mapper->graph().cameras()[0].height(), 16u);
  ASSERT_EQ(result.loaded().views().size(), 3u);
  const domain::frame::OptimizationView& view = result.loaded().views()[0];
  EXPECT_EQ(view.camera().width(), 8);
  EXPECT_EQ(view.camera().height(), 16);
  const std::shared_ptr<const domain::frame::RgbImage> codes =
      options.view_image_cache()->ReadCodes(view.image());
  ASSERT_NE(codes, nullptr);
  EXPECT_EQ(codes->width(), 8);
  EXPECT_EQ(std::distance(std::filesystem::directory_iterator(root.path()),
                          std::filesystem::directory_iterator()),
            1)
      << "only the frames folder: no upright copies";
}

TEST(PoseSolveWithSfmTest, AMappingFailureNamesItsCause) {
  domain::sfm::SparseMappingResult mapped;
  mapped.set_failure(domain::sfm::SparseMappingFailure::kNoConnectedImages);
  EXPECT_EQ(SolveThreeFramesWith(std::make_shared<FakeSparseMapper>(mapped)).failure(),
            PoseSolveWithSfmFailure::kNoConnectedImages);
  mapped.set_failure(domain::sfm::SparseMappingFailure::kUnwritableModel);
  EXPECT_EQ(SolveThreeFramesWith(std::make_shared<FakeSparseMapper>(mapped)).failure(),
            PoseSolveWithSfmFailure::kUnwritableModel);
}

TEST(PoseSolveWithSfmTest, AnImageThatCannotBeUsedNamesItsFile) {
  const ScopedTempDirectory root;
  std::vector<std::filesystem::path> frames = WriteFrames(root.path() / "frames", 3);
  std::ofstream(frames[1], std::ios::binary) << "not an image";
  const PoseSolveWithSfmResult unreadable =
      Solve(root.path(), frames, PoseSolveWithSfmOptions(), std::make_shared<FakeSparseMapper>());
  EXPECT_EQ(unreadable.failure(), PoseSolveWithSfmFailure::kUnreadableImage);
  EXPECT_EQ(unreadable.failure_path().filename(), "frame_1.png");

  domain::frame::RgbImage smaller;
  smaller.set_width(kImageWidth / 2);
  smaller.set_height(kImageHeight / 2);
  smaller.pixels().assign(static_cast<std::size_t>(smaller.width() * smaller.height() * 3), 60);
  ASSERT_TRUE(io::ImageWriter::Run(smaller, frames[1]));
  const PoseSolveWithSfmResult mismatched =
      Solve(root.path(), frames, PoseSolveWithSfmOptions(), std::make_shared<FakeSparseMapper>());
  EXPECT_EQ(mismatched.failure(), PoseSolveWithSfmFailure::kImageSizeMismatch);
  EXPECT_EQ(mismatched.failure_path().filename(), "frame_1.png");
}

TEST(PoseSolveWithSfmTest, AStoppedMapperStopsTheSolve) {
  domain::sfm::SparseMappingResult mapped;
  mapped.set_is_stopped(true);

  const PoseSolveWithSfmResult result =
      SolveThreeFramesWith(std::make_shared<FakeSparseMapper>(mapped));

  EXPECT_TRUE(result.is_stopped());
  EXPECT_EQ(result.failure(), PoseSolveWithSfmFailure::kNone);
}

TEST(PoseSolveWithSfmTest, AStopRequestEndsTheSolveBeforeMapping) {
  const ScopedTempDirectory root;
  std::stop_source stop;
  stop.request_stop();
  const std::shared_ptr<FakeSparseMapper> mapper = std::make_shared<FakeSparseMapper>();

  const PoseSolveWithSfmResult result = Solve(root.path(), WriteFrames(root.path() / "frames", 3),
                                              PoseSolveWithSfmOptions(), mapper, stop.get_token());

  EXPECT_TRUE(result.is_stopped());
  EXPECT_EQ(mapper->run_count(), 0u);
}

TEST(PoseSolveWithSfmTest, EveryImageRegisteredGivesNoRegistrationWarning) {
  const PoseSolveWithSfmResult result = SolveThreeFrames(SfmMatcherChoice::kAuto, 0);
  ASSERT_EQ(result.failure(), PoseSolveWithSfmFailure::kNone);
  EXPECT_FALSE(result.is_stopped());
  EXPECT_EQ(result.loaded().views().size(), 3u);
  EXPECT_EQ(result.registration().unregistered_count(), 0u);
  EXPECT_EQ(result.registration_warning(), SfmRegistrationWarning::kNone);
}

TEST(PoseSolveWithSfmTest,
     AnUnregisteredImageAfterExhaustiveMatchingWarnsThatMatchingWasExhaustive) {
  const PoseSolveWithSfmResult result = SolveThreeFrames(SfmMatcherChoice::kExhaustive, 1);
  ASSERT_EQ(result.failure(), PoseSolveWithSfmFailure::kNone);
  EXPECT_EQ(result.matcher(), SfmMatcher::kExhaustive);
  EXPECT_EQ(result.registration().input_count(), 3u);
  EXPECT_EQ(result.registration().unregistered_count(), 1u);
  EXPECT_EQ(result.registration_warning(),
            SfmRegistrationWarning::kUnregisteredWithExhaustiveMatcher);
}

TEST(PoseSolveWithSfmTest, AnUnregisteredImageAfterOtherMatchingWarnsOfUnregisteredImages) {
  const PoseSolveWithSfmResult result = SolveThreeFrames(SfmMatcherChoice::kSequential, 1);
  ASSERT_EQ(result.failure(), PoseSolveWithSfmFailure::kNone);
  EXPECT_EQ(result.matcher(), SfmMatcher::kSequential);
  EXPECT_EQ(result.registration().unregistered_count(), 1u);
  EXPECT_EQ(result.registration_warning(), SfmRegistrationWarning::kUnregisteredImages);
}

TEST(PoseSolveWithSfmTest, AFailedSolveGivesNoRegistrationWarning) {
  const PoseSolveWithSfmResult result = SolveThreeFrames(SfmMatcherChoice::kAuto, 3);
  EXPECT_NE(result.failure(), PoseSolveWithSfmFailure::kNone);
  EXPECT_EQ(result.registration_warning(), SfmRegistrationWarning::kNone);
}

}  // namespace phase::core::module
