#include "core/geometry/subset_selection/view_visit_scheduler.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <vector>

namespace phase::core::geometry {

static std::vector<ViewVisit> RecordVisits(ViewVisitScheduler* scheduler, int iteration_count) {
  std::vector<ViewVisit> visits;
  for (int iteration = 0; iteration < iteration_count; ++iteration) {
    visits.push_back(scheduler->Run(iteration));
  }
  return visits;
}

TEST(ViewVisitSchedulerTest, VisitsEveryViewOncePerEpoch) {
  ViewVisitScheduler scheduler(5, 7);
  const std::vector<ViewVisit> visits = RecordVisits(&scheduler, 15);
  for (int epoch = 0; epoch < 3; ++epoch) {
    std::vector<int> views;
    for (int position = 0; position < 5; ++position) {
      views.push_back(visits[static_cast<std::size_t>(epoch * 5 + position)].view_index());
    }
    std::sort(views.begin(), views.end());
    EXPECT_EQ(views, (std::vector<int>{0, 1, 2, 3, 4})) << "epoch " << epoch;
  }
}

TEST(ViewVisitSchedulerTest, NextViewIsTheViewOfTheFollowingIteration) {
  ViewVisitScheduler scheduler(4, 11);
  const std::vector<ViewVisit> visits = RecordVisits(&scheduler, 13);
  for (std::size_t index = 0; index + 1 < visits.size(); ++index) {
    EXPECT_EQ(visits[index].next_view_index(), visits[index + 1].view_index()) << index;
  }
}

TEST(ViewVisitSchedulerTest, SameSeedGivesTheSameOrderAndOtherSeedsDiffer) {
  ViewVisitScheduler first(8, 3);
  ViewVisitScheduler second(8, 3);
  ViewVisitScheduler other(8, 4);
  std::vector<int> first_views;
  std::vector<int> second_views;
  std::vector<int> other_views;
  for (int iteration = 0; iteration < 24; ++iteration) {
    first_views.push_back(first.Run(iteration).view_index());
    second_views.push_back(second.Run(iteration).view_index());
    other_views.push_back(other.Run(iteration).view_index());
  }
  EXPECT_EQ(first_views, second_views);
  EXPECT_NE(first_views, other_views);
}

}  // namespace phase::core::geometry
