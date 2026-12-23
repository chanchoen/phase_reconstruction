#include "core/geometry/optimization/training_schedule_calculator.h"

#include <gtest/gtest.h>

#include "domain/frame/pinhole_camera.h"
#include "domain/splat/optimization_settings.h"

namespace phase::core::geometry {

TEST(TrainingScheduleCalculatorTest, EveryBandTurnsOnByHalfTheRun) {
  domain::splat::OptimizationSettings settings;
  settings.set_max_iterations(3000);
  EXPECT_EQ(TrainingScheduleCalculator::CalculateActiveShDegree(settings, 3, 0), 0);
  EXPECT_EQ(TrainingScheduleCalculator::CalculateActiveShDegree(settings, 3, 499), 0);
  EXPECT_EQ(TrainingScheduleCalculator::CalculateActiveShDegree(settings, 3, 500), 1);
  EXPECT_EQ(TrainingScheduleCalculator::CalculateActiveShDegree(settings, 3, 1500), 3);
  EXPECT_EQ(TrainingScheduleCalculator::CalculateActiveShDegree(settings, 2, 2999), 2);
  settings.set_max_iterations(3);
  EXPECT_EQ(TrainingScheduleCalculator::CalculateActiveShDegree(settings, 3, 1), 1);
}

TEST(TrainingScheduleCalculatorTest, TheIntervalFollowsTheHighestTrainedDegree) {
  domain::splat::OptimizationSettings settings;
  settings.set_max_iterations(3000);
  settings.set_max_sh_degree(2);
  EXPECT_EQ(TrainingScheduleCalculator::CalculateActiveShDegree(settings, 2, 749), 0);
  EXPECT_EQ(TrainingScheduleCalculator::CalculateActiveShDegree(settings, 2, 750), 1);
  EXPECT_EQ(TrainingScheduleCalculator::CalculateActiveShDegree(settings, 2, 1500), 2);
}

TEST(TrainingScheduleCalculatorTest, ContinuousScaleFallsGeometricallyToFullResolution) {
  domain::splat::OptimizationSettings settings;
  settings.set_max_iterations(1000);
  EXPECT_FLOAT_EQ(TrainingScheduleCalculator::CalculateResolutionScale(settings, 0), 4.0f);
  EXPECT_NEAR(TrainingScheduleCalculator::CalculateResolutionScale(settings, 250), 2.0f, 1e-5f);
  EXPECT_FLOAT_EQ(TrainingScheduleCalculator::CalculateResolutionScale(settings, 500), 1.0f);
  EXPECT_FALSE(TrainingScheduleCalculator::IsFullResolution(settings, 499));
  EXPECT_TRUE(TrainingScheduleCalculator::IsFullResolution(settings, 500));
}

TEST(TrainingScheduleCalculatorTest, ContinuousLongSideIsQuantizedAndBounded) {
  domain::splat::OptimizationSettings settings;
  settings.set_max_iterations(1000);
  domain::frame::PinholeCamera camera;
  camera.set_width(800);
  camera.set_height(533);
  EXPECT_EQ(TrainingScheduleCalculator::CalculateTrainingLongSide(settings, camera, 0), 192);
  EXPECT_EQ(TrainingScheduleCalculator::CalculateTrainingLongSide(settings, camera, 250), 416);
  EXPECT_EQ(TrainingScheduleCalculator::CalculateTrainingLongSide(settings, camera, 600), 800);
}

TEST(TrainingScheduleCalculatorTest, TheShortestTrainingSideIsOneQuantum) {
  domain::splat::OptimizationSettings settings;
  settings.set_max_iterations(1000);
  domain::frame::PinholeCamera camera;
  camera.set_width(64);
  camera.set_height(48);
  EXPECT_EQ(TrainingScheduleCalculator::CalculateTrainingLongSide(settings, camera, 0), 32);
}

}  // namespace phase::core::geometry
