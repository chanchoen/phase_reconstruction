#include "core/module/reconstruction/view_loading/view_image_decode_queue.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <stop_token>
#include <string>
#include <thread>
#include <vector>

#include "wrapped_external/tbb_include.h"

#include "core/cache/view_image_cache.h"
#include "core/module/reconstruction/view_loading/optimization_view_loading_options.h"
#include "core/module/reconstruction/view_loading/view_image_loading_state.h"
#include "domain/frame/sparse_model.h"
#include "test_support/recording_progress_reporter.h"
#include "view_image_test_support.h"

namespace phase::core::module {

using ::phase::test_support::RecordingProgressReporter;
using test_support::ViewImageFixture;

struct QueuedViews {
  static constexpr int kViewCount_ = 6;
  static constexpr int kShadeStep_ = 20;

  std::shared_ptr<cache::ViewImageCache> cache = std::make_shared<cache::ViewImageCache>();
  domain::frame::SparseCamera sparse_camera = test_support::MakePinholeSparseCamera(1);
  std::vector<domain::frame::SparseImage> images;
};

static std::unique_ptr<QueuedViews> MakeQueuedViews(ViewImageLoadingState* state) {
  std::unique_ptr<QueuedViews> queued = std::make_unique<QueuedViews>();
  for (int index = 0; index < QueuedViews::kViewCount_; ++index) {
    const std::string name = "view_" + std::to_string(index) + ".png";
    queued->images.push_back(
        test_support::MakeSparseImage(static_cast<std::uint32_t>(index + 1), 1, name));
  }
  for (std::size_t index = 0; index < queued->images.size(); ++index) {
    state->plans().push_back(test_support::MakePinholePlan(
        queued->sparse_camera, queued->images[index],
        test_support::StoreShadedImage(
            *queued->cache, static_cast<std::uint8_t>(QueuedViews::kShadeStep_ * index))));
  }
  return queued;
}

static std::size_t CountDecodedViews(const ViewImageLoadingState& state) {
  std::size_t count = 0;
  for (const auto& outcome : state.outcomes()) {
    count += outcome.view().image().width() > 0 ? 1 : 0;
  }
  return count;
}

TEST(ViewImageDecodeQueueTest, DecodesEveryPlannedViewAndLeavesSkippedPlansEmpty) {
  ViewImageLoadingState state;
  const std::unique_ptr<QueuedViews> queued = MakeQueuedViews(&state);
  state.plans()[2].set_skip_reason(ViewImageSkipReason::kMissingFile);
  OptimizationViewLoadingOptions options;
  options.set_max_long_side(0);
  options.set_view_image_cache(queued->cache);
  RecordingProgressReporter progress;

  ViewImageDecodeQueue::Run(options, progress, std::stop_token(), &state);

  ASSERT_EQ(state.outcomes().size(), state.plans().size());
  for (std::size_t index = 0; index < state.outcomes().size(); ++index) {
    SCOPED_TRACE(index);
    const ViewImageOutcome& outcome = state.outcomes()[index];
    EXPECT_FALSE(outcome.skip_reason().has_value());
    if (index == 2) {
      EXPECT_EQ(outcome.view().image().width(), 0);
      continue;
    }
    ASSERT_NE(queued->cache->ReadCodes(outcome.view().image()), nullptr);
    EXPECT_EQ(
        queued->cache->ReadCodes(outcome.view().image())->pixels(),
        test_support::MakeShadedImage(ViewImageFixture::kWidth_, ViewImageFixture::kHeight_,
                                      static_cast<std::uint8_t>(QueuedViews::kShadeStep_ * index))
            .pixels());
  }
  const std::vector<float> fractions = progress.fractions();
  const std::vector<std::thread::id> threads = progress.threads();
  ASSERT_FALSE(fractions.empty());
  EXPECT_FLOAT_EQ(fractions.back(), 1.0f);
  for (std::size_t index = 0; index < fractions.size(); ++index) {
    EXPECT_EQ(threads[index], std::this_thread::get_id());
    if (index > 0) {
      EXPECT_GT(fractions[index], fractions[index - 1]);
    }
  }
}

TEST(ViewImageDecodeQueueTest, AStopBeforeDecodingLeavesEveryOutcomeEmpty) {
  ViewImageLoadingState state;
  const std::unique_ptr<QueuedViews> queued = MakeQueuedViews(&state);
  std::stop_source stop_source;
  stop_source.request_stop();
  RecordingProgressReporter progress;

  OptimizationViewLoadingOptions options;
  options.set_view_image_cache(queued->cache);
  ViewImageDecodeQueue::Run(options, progress, stop_source.get_token(), &state);

  ASSERT_EQ(state.outcomes().size(), state.plans().size());
  EXPECT_EQ(CountDecodedViews(state), 0u);
  for (const auto& outcome : state.outcomes()) {
    EXPECT_FALSE(outcome.skip_reason().has_value());
  }
  ASSERT_FALSE(progress.fractions().empty());
  EXPECT_FLOAT_EQ(progress.fractions().back(), 1.0f);
}

TEST(ViewImageDecodeQueueTest, AStopDuringDecodingKeepsOnlyTheViewsDecodedBeforeIt) {
  ViewImageLoadingState state;
  const std::unique_ptr<QueuedViews> queued = MakeQueuedViews(&state);
  std::stop_source stop_source;
  test_support::StoppingProgressReporter progress(stop_source);
  OptimizationViewLoadingOptions options;
  options.set_max_long_side(0);
  options.set_view_image_cache(queued->cache);

  tbb::task_arena single_thread(1);
  single_thread.execute([&options, &progress, &stop_source, &state] {
    ViewImageDecodeQueue::Run(options, progress, stop_source.get_token(), &state);
  });

  ASSERT_EQ(state.outcomes().size(), state.plans().size());
  EXPECT_EQ(CountDecodedViews(state), 1u);
  for (std::size_t index = 0; index < state.outcomes().size(); ++index) {
    const ViewImageOutcome& outcome = state.outcomes()[index];
    EXPECT_FALSE(outcome.skip_reason().has_value()) << index;
    if (outcome.view().image().width() > 0) {
      ASSERT_NE(queued->cache->ReadCodes(outcome.view().image()), nullptr);
      EXPECT_EQ(
          queued->cache->ReadCodes(outcome.view().image())->pixels(),
          test_support::MakeShadedImage(ViewImageFixture::kWidth_, ViewImageFixture::kHeight_,
                                        static_cast<std::uint8_t>(QueuedViews::kShadeStep_ * index))
              .pixels());
    }
  }
  ASSERT_EQ(progress.fractions().size(), static_cast<std::size_t>(QueuedViews::kViewCount_));
  EXPECT_FLOAT_EQ(progress.fractions().back(), 1.0f);
}

}  // namespace phase::core::module
