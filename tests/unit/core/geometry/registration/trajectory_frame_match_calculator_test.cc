#include "core/geometry/registration/trajectory_frame_match_calculator.h"

#include <gtest/gtest.h>

#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "test_support/trajectory_test_support.h"

namespace phase::core::geometry {

static domain::frame::CameraTrajectory Trajectory() {
  domain::frame::CameraTrajectory trajectory;
  const double times[] = {10.0, 10.1, 10.2, 10.6};
  for (int index = 0; index < 4; ++index) {
    domain::frame::TrajectorySample sample;
    sample.set_name("s" + std::to_string(index));
    sample.set_time_s(times[index]);
    sample.set_world_from_camera(io::test_support::MakePose(
        {0.0, 0.0, 1.0}, 0.1 * index, {static_cast<double>(index), 0.0, 0.0}));
    domain::frame::TrajectoryIntrinsics intrinsics;
    intrinsics.set_fx(100.0 + index);
    intrinsics.set_fy(100.0);
    intrinsics.set_cx(50.0);
    intrinsics.set_cy(40.0);
    sample.set_intrinsics(intrinsics);
    trajectory.samples().push_back(sample);
  }
  return trajectory;
}

static std::shared_ptr<TrajectoryFrameMatchResult> Match(
    const std::vector<std::pair<std::string, std::optional<double>>>& named_times, double tolerance,
    double offset = 0.0) {
  std::vector<TrajectoryFrame> frames;
  for (const auto& [name, timestamp] : named_times) {
    TrajectoryFrame frame;
    frame.set_name(name);
    frame.set_timestamp(timestamp);
    frames.push_back(frame);
  }
  TrajectoryFrameMatchOptions options;
  options.set_time_tolerance(tolerance);
  options.set_time_offset(offset);
  return TrajectoryFrameMatchCalculator::Run(frames, Trajectory(), options);
}

static double Angle(const Eigen::Matrix4d& pose) {
  return std::atan2(pose(1, 0), pose(0, 0));
}

TEST(TrajectoryFrameMatchCalculator, NamesWinOverTimes) {
  const TrajectoryFrameMatchResult result = *Match({{"s2", 10.0}}, 0.02);
  ASSERT_EQ(result.matches().size(), 1u);
  EXPECT_EQ(result.matches()[0].kind(), TrajectoryMatchKind::kName);
  EXPECT_EQ(result.matches()[0].nearest_sample(), 2u);
  EXPECT_EQ(result.matches()[0].time_difference(), 0.0);
  EXPECT_EQ(result.matches()[0].intrinsics()->fx(), 102.0);
}

TEST(TrajectoryFrameMatchCalculator, ExactTimesTakeTheSample) {
  const TrajectoryFrameMatchResult result = *Match({{"a", 10.1000000004}}, 0.0);
  ASSERT_EQ(result.matches().size(), 1u);
  EXPECT_EQ(result.matches()[0].kind(), TrajectoryMatchKind::kExactTime);
  EXPECT_EQ(result.matches()[0].nearest_sample(), 1u);
}

TEST(TrajectoryFrameMatchCalculator, InterpolatesBetweenCloseNeighbors) {
  const TrajectoryFrameMatchResult result = *Match({{"a", 10.125}}, 0.05);
  ASSERT_EQ(result.matches().size(), 1u);
  const TrajectoryFrameMatch& match = result.matches()[0];
  EXPECT_EQ(match.kind(), TrajectoryMatchKind::kInterpolated);
  EXPECT_NEAR(match.world_from_camera()(0, 3), 1.25, 1e-9);
  EXPECT_NEAR(Angle(match.world_from_camera()), 0.125, 1e-9);
  EXPECT_EQ(match.nearest_sample(), 1u);
  EXPECT_NEAR(match.time_difference(), 0.025, 1e-9);
  EXPECT_EQ(match.intrinsics()->fx(), 101.0);
}

TEST(TrajectoryFrameMatchCalculator, UsesTheNearestSampleWithinToleranceAcrossWideGaps) {
  TrajectoryFrameMatchResult result = *Match({{"a", 10.21}, {"b", 10.4}, {"c", 10.59}}, 0.02);
  ASSERT_EQ(result.matches().size(), 2u);
  EXPECT_EQ(result.matches()[0].kind(), TrajectoryMatchKind::kNearest);
  EXPECT_EQ(result.matches()[0].nearest_sample(), 2u);
  EXPECT_EQ(result.matches()[1].frame_index(), 2u);
  EXPECT_EQ(result.matches()[1].nearest_sample(), 3u);
  ASSERT_EQ(result.skips().size(), 1u);
  EXPECT_EQ(result.skips()[0].frame_index(), 1u);
  EXPECT_EQ(result.skips()[0].reason(), TrajectoryMatchSkipReason::kOutOfTolerance);
}

TEST(TrajectoryFrameMatchCalculator, NeverExtrapolatesPastTheEnds) {
  TrajectoryFrameMatchResult result =
      *Match({{"before", 9.99}, {"far_before", 9.9}, {"after", 10.61}, {"far_after", 11.0}}, 0.02);
  ASSERT_EQ(result.matches().size(), 2u);
  EXPECT_EQ(result.matches()[0].nearest_sample(), 0u);
  EXPECT_EQ(result.matches()[0].kind(), TrajectoryMatchKind::kNearest);
  EXPECT_TRUE(result.matches()[0].world_from_camera().isApprox(
      Trajectory().samples()[0].world_from_camera()));
  EXPECT_EQ(result.matches()[1].nearest_sample(), 3u);
  EXPECT_EQ(result.skips().size(), 2u);
}

TEST(TrajectoryFrameMatchCalculator, ToleranceBoundaryAndTies) {
  EXPECT_EQ(Match({{"a", 10.62}}, 0.025)->matches().size(), 1u);
  EXPECT_EQ(Match({{"a", 10.63}}, 0.025)->matches().size(), 0u);
  EXPECT_EQ(Match({{"a", 10.4}}, 0.21)->matches()[0].kind(), TrajectoryMatchKind::kInterpolated);
  EXPECT_EQ(Match({{"a", 10.4}}, 0.19)->skips().size(), 1u);
}

TEST(TrajectoryFrameMatchCalculator, AppliesTheTimeOffsetAndSkipsFramesWithoutTime) {
  TrajectoryFrameMatchResult result = *Match({{"t", 0.1}, {"untimed", std::nullopt}}, 0.001, 10.0);
  ASSERT_EQ(result.matches().size(), 1u);
  EXPECT_EQ(result.matches()[0].nearest_sample(), 1u);
  ASSERT_EQ(result.skips().size(), 1u);
  EXPECT_EQ(result.skips()[0].reason(), TrajectoryMatchSkipReason::kNoSample);
}

TEST(TrajectoryFrameMatchCalculator, RejectsInvalidOptions) {
  EXPECT_EQ(Match({{"a", 1.0}}, -1.0), nullptr);
  EXPECT_EQ(Match({{"a", 1.0}}, std::nan("")), nullptr);
  EXPECT_EQ(Match({{"a", 1.0}}, 0.1, INFINITY), nullptr);
}

}  // namespace phase::core::geometry
