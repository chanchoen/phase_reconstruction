#include "apps/library/solve_poses_use_case.h"

#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/ports/common/null_progress_reporter.h"
#include "test_support/fake_image_feature_extractor.h"
#include "test_support/fake_image_feature_matcher.h"
#include "test_support/fake_sparse_mapper.h"

namespace phase::apps::library {

static std::string FailureOf(const std::vector<std::string>& image_names) {
  core::module::PoseSolveWithSfmOptions options;
  options.set_view_image_cache(std::make_shared<core::cache::ViewImageCache>(1 << 20));
  const std::shared_ptr<phase::test_support::FakeSparseMapper> mapper =
      std::make_shared<phase::test_support::FakeSparseMapper>();
  try {
    SolvePosesUseCase::Run(image_names, options,
                           std::make_shared<phase::test_support::FakeImageFeatureExtractor>(),
                           std::make_shared<phase::test_support::FakeImageFeatureMatcher>(), mapper,
                           std::make_shared<core::ports::NullProgressReporter>(), {});
  } catch (const std::runtime_error& error) {
    EXPECT_EQ(mapper->run_count(), 0u);
    return error.what();
  }
  return std::string();
}

TEST(SolvePosesUseCaseTest, SaysThatTwoImagesAreNeeded) {
  EXPECT_EQ(FailureOf({}), "Structure from motion needs at least two images.");
  EXPECT_EQ(FailureOf({"0_a.jpg"}), "Structure from motion needs at least two images.");
}

TEST(SolvePosesUseCaseTest, NamesTheImageThatCannotBeRead) {
  const std::string failure = FailureOf({"0_a.jpg", "1_b.jpg"});
  EXPECT_NE(failure.find("An image could not be read"), std::string::npos) << failure;
}

}  // namespace phase::apps::library
