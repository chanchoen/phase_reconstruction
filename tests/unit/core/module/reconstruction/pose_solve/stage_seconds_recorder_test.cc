#include "core/module/reconstruction/pose_solve/stage_seconds_recorder.h"

#include <gtest/gtest.h>

#include <string>
#include <utility>
#include <vector>

namespace phase::core::module {

TEST(StageSecondsRecorderTest, AppendsOneEntryPerFinishedStageInOrder) {
  std::vector<std::pair<std::string, double>> stage_seconds;
  StageSecondsRecorder recorder(stage_seconds);

  recorder.Finish("first");
  recorder.Finish("second");

  ASSERT_EQ(stage_seconds.size(), 2u);
  EXPECT_EQ(stage_seconds[0].first, "first");
  EXPECT_EQ(stage_seconds[1].first, "second");
  EXPECT_GE(stage_seconds[0].second, 0.0);
  EXPECT_GE(stage_seconds[1].second, 0.0);
}

TEST(StageSecondsRecorderTest, KeepsEntriesAlreadyInTheList) {
  std::vector<std::pair<std::string, double>> stage_seconds = {{"earlier", 2.0}};
  StageSecondsRecorder recorder(stage_seconds);

  recorder.Finish("next");

  ASSERT_EQ(stage_seconds.size(), 2u);
  EXPECT_EQ(stage_seconds[0].first, "earlier");
  EXPECT_DOUBLE_EQ(stage_seconds[0].second, 2.0);
}

}  // namespace phase::core::module
