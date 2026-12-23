#ifndef CORE_GEOMETRY_OPTIMIZATION_TRAINING_SCHEDULE_CALCULATOR_H_
#define CORE_GEOMETRY_OPTIMIZATION_TRAINING_SCHEDULE_CALCULATOR_H_

#include "domain/frame/pinhole_camera.h"
#include "domain/splat/optimization_settings.h"

namespace phase::core::geometry {
class TrainingScheduleCalculator {
 public:
  static float CalculateResolutionScale(const domain::splat::OptimizationSettings& settings,
                                        int iteration);
  static int CalculateTrainingLongSide(const domain::splat::OptimizationSettings& settings,
                                       const domain::frame::PinholeCamera& camera, int iteration);
  static bool IsFullResolution(const domain::splat::OptimizationSettings& settings, int iteration);
  static int CalculateActiveShDegree(const domain::splat::OptimizationSettings& settings,
                                     int sh_degree, int iteration);

 private:
  static int CalculateShDegreeInterval(const domain::splat::OptimizationSettings& settings);

  static constexpr int kLongSideQuantum_ = 32;
  static constexpr float kResolutionScheduleScale_ = 4.0f;
  static constexpr float kResolutionScheduleFraction_ = 0.5f;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_OPTIMIZATION_TRAINING_SCHEDULE_CALCULATOR_H_
