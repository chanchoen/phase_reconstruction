#include "core/geometry/image/keyframe_selector.h"

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <random>
#include <vector>

namespace phase::core::geometry {

static std::vector<int> Simulate(const std::vector<double>& positions,
                                 const std::vector<float>& sharpness,
                                 const KeyframeSelectionOptions& options) {
  KeyframeSelector selector(options);
  std::vector<int> selected;
  std::optional<double> reference_position;
  for (std::size_t frame = 0; frame < positions.size(); ++frame) {
    domain::frame::FrameRecord record;
    record.set_index(static_cast<int>(frame));
    record.set_timestamp(static_cast<double>(frame) / 30.0);
    record.set_sharpness(sharpness[frame]);
    record.set_difference_to_keyframe(
        reference_position.has_value()
            ? static_cast<float>(std::abs(positions[frame] - *reference_position))
            : 1.0f);
    if (std::optional<domain::frame::FrameRecord> keyframe = selector.Run(record)) {
      selected.push_back(keyframe->index());
      reference_position = positions[static_cast<std::size_t>(keyframe->index())];
    }
  }
  if (std::optional<domain::frame::FrameRecord> keyframe = selector.Finish()) {
    selected.push_back(keyframe->index());
  }
  return selected;
}

static KeyframeSelectionOptions Options(int window, int max_interval) {
  KeyframeSelectionOptions options;
  options.set_sharpness_window(window);
  options.set_max_interval(max_interval);
  return options;
}

TEST(KeyframeSelectorTest, DefaultsMatchContract) {
  const KeyframeSelectionOptions options;
  EXPECT_FLOAT_EQ(options.min_difference(), 0.08f);
  EXPECT_EQ(options.max_interval(), 30);
  EXPECT_EQ(options.sharpness_window(), 5);
  EXPECT_EQ(options.sharpness_history(), 60);
  EXPECT_FLOAT_EQ(options.sharpness_quantile(), 0.5f);
  EXPECT_FLOAT_EQ(options.min_relative_sharpness(), 0.5f);
  EXPECT_FLOAT_EQ(options.min_sharpness(), 0.0f);
}

TEST(KeyframeSelectorTest, IntervalTriggerOnStaticCamera) {
  const std::vector<double> positions(100, 0.0);
  const std::vector<float> sharpness(100, 1.0f);
  EXPECT_EQ(Simulate(positions, sharpness, Options(1, 30)), (std::vector<int>{0, 30, 60, 90}));
  EXPECT_EQ(Simulate(positions, sharpness, Options(5, 30)), (std::vector<int>{4, 38, 72}));
}

TEST(KeyframeSelectorTest, DifferenceTriggerIsInclusiveAndMeasuredFromLastKeyframe) {
  std::vector<double> positions(30, 0.0);
  for (std::size_t frame = 10; frame < positions.size(); ++frame) {
    positions[frame] = static_cast<double>(frame - 9) / 32.0;
  }
  const std::vector<float> sharpness(30, 1.0f);
  KeyframeSelectionOptions options = Options(1, 1000);
  options.set_min_difference(0.125f);
  EXPECT_EQ(Simulate(positions, sharpness, options), (std::vector<int>{0, 13, 17, 21, 25, 29}));
}

TEST(KeyframeSelectorTest, PicksSharpestOfForwardWindowWithLaterTieBreak) {
  std::vector<double> positions(20, 0.0);
  for (std::size_t frame = 10; frame < positions.size(); ++frame) {
    positions[frame] = 1.0;
  }
  std::vector<float> sharpness(20, 5.0f);
  const std::vector<float> first_window = {1, 3, 2, 5, 4};
  const std::vector<float> second_window = {2, 9, 4, 9, 1};
  for (std::size_t offset = 0; offset < 5; ++offset) {
    sharpness[offset] = first_window[offset];
    sharpness[10 + offset] = second_window[offset];
  }
  EXPECT_EQ(Simulate(positions, sharpness, Options(5, 1000)), (std::vector<int>{3, 13}));
}

TEST(KeyframeSelectorTest, NeverPicksFrameBeforeItsTrigger) {
  std::vector<double> positions(16, 0.0);
  for (std::size_t frame = 10; frame < positions.size(); ++frame) {
    positions[frame] = 1.0;
  }
  std::vector<float> sharpness(16, 2.0f);
  sharpness[7] = 50.0f;
  sharpness[12] = 3.0f;
  EXPECT_EQ(Simulate(positions, sharpness, Options(3, 1000)), (std::vector<int>{2, 12}));
}

TEST(KeyframeSelectorTest, RejectsBlurBurstUntilASharpFrameArrives) {
  std::vector<double> positions(20, 0.0);
  std::vector<float> sharpness(20, 10.0f);
  for (std::size_t frame = 10; frame < positions.size(); ++frame) {
    positions[frame] = 1.0;
  }
  for (std::size_t frame = 10; frame <= 13; ++frame) {
    sharpness[frame] = 1.0f;
  }
  sharpness[14] = 8.0f;
  KeyframeSelectionOptions options = Options(3, 1000);
  options.set_sharpness_history(10);
  options.set_sharpness_quantile(0.5f);
  options.set_min_relative_sharpness(1.0f);
  EXPECT_EQ(Simulate(positions, sharpness, options), (std::vector<int>{2, 15}));
  options.set_min_relative_sharpness(0.5f);
  EXPECT_EQ(Simulate(positions, sharpness, options), (std::vector<int>{2, 14}));
  options.set_sharpness_quantile(0.0f);
  EXPECT_EQ(Simulate(positions, sharpness, options), (std::vector<int>{2, 12}));
}

TEST(KeyframeSelectorTest, RelativeToleranceIgnoresSlowContentDrift) {
  std::vector<double> positions(40, 0.0);
  std::vector<float> sharpness(40, 0.0f);
  for (std::size_t frame = 0; frame < positions.size(); ++frame) {
    positions[frame] = static_cast<double>(frame) / 32.0;
    sharpness[frame] = 100.0f - static_cast<float>(frame);
  }
  KeyframeSelectionOptions options = Options(1, 1000);
  options.set_min_difference(0.125f);
  EXPECT_EQ(Simulate(positions, sharpness, options),
            (std::vector<int>{0, 4, 8, 12, 16, 20, 24, 28, 32, 36}));
  options.set_min_relative_sharpness(1.0f);
  EXPECT_EQ(Simulate(positions, sharpness, options), (std::vector<int>{0}));
}

TEST(KeyframeSelectorTest, DefaultsSkipATwentyFrameBlurBurstEntirely) {
  std::vector<double> positions(70, 0.0);
  std::vector<float> sharpness(70, 10.0f);
  for (std::size_t frame = 40; frame < positions.size(); ++frame) {
    positions[frame] = 1.0;
  }
  for (std::size_t frame = 40; frame < 60; ++frame) {
    sharpness[frame] = 1.0f;
  }
  EXPECT_EQ(Simulate(positions, sharpness, KeyframeSelectionOptions{}),
            (std::vector<int>{4, 38, 60}));
}

TEST(KeyframeSelectorTest, BlurThresholdAdaptsToPersistentBlur) {
  std::vector<double> positions(25, 0.0);
  std::vector<float> sharpness(25, 10.0f);
  for (std::size_t frame = 10; frame < positions.size(); ++frame) {
    positions[frame] = 1.0;
    sharpness[frame] = 1.0f;
  }
  KeyframeSelectionOptions options = Options(3, 1000);
  options.set_sharpness_history(10);
  options.set_sharpness_quantile(0.5f);
  EXPECT_EQ(Simulate(positions, sharpness, options), (std::vector<int>{2, 15}));
}

TEST(KeyframeSelectorTest, AbsoluteSharpnessFloorSkipsFeaturelessFrames) {
  const std::vector<double> positions(10, 0.0);
  std::vector<float> sharpness(10, 0.0f);
  sharpness[7] = 2.0f;
  KeyframeSelectionOptions options = Options(3, 1000);
  options.set_min_sharpness(0.5f);
  EXPECT_EQ(Simulate(positions, sharpness, options), (std::vector<int>{7}));
}

TEST(KeyframeSelectorTest, FinishDecidesPartialWindow) {
  std::vector<double> positions(12, 0.0);
  positions[10] = 1.0;
  positions[11] = 1.0;
  std::vector<float> sharpness(12, 1.0f);
  sharpness[10] = 4.0f;
  sharpness[11] = 3.0f;
  EXPECT_EQ(Simulate(positions, sharpness, Options(5, 1000)), (std::vector<int>{4, 10}));
}

TEST(KeyframeSelectorTest, FinishWithoutPendingTriggerReturnsNothing) {
  KeyframeSelector selector(Options(1, 1000));
  EXPECT_FALSE(selector.Finish().has_value());
  domain::frame::FrameRecord record;
  ASSERT_TRUE(selector.Run(record).has_value());
  record.set_index(1);
  record.set_difference_to_keyframe(0.0f);
  EXPECT_FALSE(selector.Run(record).has_value());
  EXPECT_FALSE(selector.Finish().has_value());
}

TEST(KeyframeSelectorTest, CarriesRecordFieldsThrough) {
  KeyframeSelector selector(Options(2, 1000));
  domain::frame::FrameRecord first;
  first.set_index(40);
  first.set_timestamp(1.25);
  first.set_sharpness(3.0f);
  first.set_difference_to_keyframe(1.0f);
  domain::frame::FrameRecord second;
  second.set_index(41);
  second.set_timestamp(1.5);
  second.set_sharpness(2.0f);
  second.set_difference_to_keyframe(1.0f);
  EXPECT_FALSE(selector.Run(first).has_value());
  const std::optional<domain::frame::FrameRecord> selected = selector.Run(second);
  ASSERT_TRUE(selected.has_value());
  EXPECT_EQ(selected->index(), 40);
  EXPECT_DOUBLE_EQ(selected->timestamp(), 1.25);
  EXPECT_FLOAT_EQ(selected->sharpness(), 3.0f);
}

TEST(KeyframeSelectorTest, IsDeterministicAndBoundsGapsWithoutBlurRejection) {
  std::mt19937 generator(11);
  std::uniform_real_distribution<double> step(0.0, 0.02);
  std::uniform_real_distribution<float> sharpness_noise(0.5f, 3.0f);
  std::vector<double> positions(500, 0.0);
  std::vector<float> sharpness(500, 1.0f);
  for (std::size_t frame = 1; frame < positions.size(); ++frame) {
    positions[frame] = positions[frame - 1] + step(generator);
    sharpness[frame] = sharpness_noise(generator);
  }
  KeyframeSelectionOptions options;
  options.set_sharpness_quantile(0.0f);
  const std::vector<int> selected = Simulate(positions, sharpness, options);
  EXPECT_EQ(Simulate(positions, sharpness, options), selected);
  ASSERT_GE(selected.size(), 10u);
  for (std::size_t keyframe = 1; keyframe < selected.size(); ++keyframe) {
    EXPECT_GT(selected[keyframe], selected[keyframe - 1]);
    EXPECT_LE(selected[keyframe] - selected[keyframe - 1],
              options.max_interval() + options.sharpness_window() - 1);
  }
}

TEST(KeyframeSelectorTest, RejectsInvalidOptionsAndRecords) {
  EXPECT_EQ(KeyframeSelectionOptions{}.Validate(), KeyframeSelectionFailure::kNone);
  KeyframeSelectionOptions options;
  options.set_max_interval(0);
  EXPECT_EQ(options.Validate(), KeyframeSelectionFailure::kCounts);
  options = {};
  options.set_sharpness_window(0);
  EXPECT_EQ(options.Validate(), KeyframeSelectionFailure::kCounts);
  options = {};
  options.set_sharpness_history(0);
  EXPECT_EQ(options.Validate(), KeyframeSelectionFailure::kCounts);
  options = {};
  options.set_sharpness_quantile(1.5f);
  EXPECT_EQ(options.Validate(), KeyframeSelectionFailure::kSharpnessQuantile);
  options = {};
  options.set_min_difference(-0.1f);
  EXPECT_EQ(options.Validate(), KeyframeSelectionFailure::kMinDifference);
  options = {};
  options.set_min_relative_sharpness(-1.0f);
  EXPECT_EQ(options.Validate(), KeyframeSelectionFailure::kMinRelativeSharpness);
  options = {};
  options.set_min_sharpness(std::numeric_limits<float>::infinity());
  EXPECT_EQ(options.Validate(), KeyframeSelectionFailure::kMinSharpness);

  KeyframeSelectionOptions single;
  single.set_sharpness_window(1);
  domain::frame::FrameRecord sharp;
  sharp.set_sharpness(1.0f);
  KeyframeSelectionOptions invalid = single;
  invalid.set_max_interval(0);
  KeyframeSelector refusing(invalid);
  EXPECT_FALSE(refusing.Run(sharp).has_value());
  EXPECT_FALSE(refusing.Finish().has_value());

  KeyframeSelector selector(single);
  domain::frame::FrameRecord record;
  record.set_sharpness(std::numeric_limits<float>::quiet_NaN());
  EXPECT_FALSE(selector.Run(record).has_value());
  record.set_sharpness(1.0f);
  record.set_difference_to_keyframe(std::numeric_limits<float>::infinity());
  EXPECT_FALSE(selector.Run(record).has_value());
  EXPECT_TRUE(selector.Run(sharp).has_value());
}

}  // namespace phase::core::geometry
