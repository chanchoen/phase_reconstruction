#include "core/module/reconstruction/training/optimization_preview_state.h"

#include <gtest/gtest.h>

#include <chrono>

namespace phase::core::module {

TEST(OptimizationPreviewStateTest, StartsAtTheClockEpoch) {
  const OptimizationPreviewState preview_state;
  EXPECT_EQ(preview_state.last_snapshot_time(), std::chrono::steady_clock::time_point());
}

TEST(OptimizationPreviewStateTest, KeepsTheSnapshotTimeItIsGiven) {
  const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
  OptimizationPreviewState preview_state;
  preview_state.set_last_snapshot_time(now);
  EXPECT_EQ(preview_state.last_snapshot_time(), now);
}

}  // namespace phase::core::module
