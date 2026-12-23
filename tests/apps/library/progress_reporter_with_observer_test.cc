#include "apps/library/progress_reporter_with_observer.h"

#include <gtest/gtest.h>

#include <vector>

#include "tests/apps/library/point_cloud_reconstruction_test_support.h"

namespace phase::apps::library {

TEST(ProgressReporterWithObserverTest, ReportsEveryFractionUnderItsStage) {
  test_support::RecordingObserver observer;
  ProgressReporterWithObserver reporter(observer, ReconstructionStage::kSolvePoses);
  reporter.Report(0.25f);
  reporter.ReportSteps(2, 2);
  EXPECT_EQ(observer.fractions(), (std::vector<float>{0.25f, 1.0f}));
  EXPECT_EQ(observer.stages(),
            (std::vector<ReconstructionStage>{ReconstructionStage::kSolvePoses,
                                              ReconstructionStage::kSolvePoses}));
}

}  // namespace phase::apps::library
