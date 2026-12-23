#include "core/geometry/optimization/training_schedule_calculator.h"

#include <algorithm>
#include <cmath>

#include "domain/splat/gaussian_set.h"

namespace phase::core::geometry {

float TrainingScheduleCalculator::CalculateResolutionScale(
    const domain::splat::OptimizationSettings& settings, int iteration) {
  const double full_iteration =
      static_cast<double>(kResolutionScheduleFraction_) * settings.max_iterations();
  if (static_cast<double>(iteration) >= full_iteration) {
    return 1.0f;
  }
  const double progress = static_cast<double>(iteration) / full_iteration;
  return static_cast<float>(
      std::pow(static_cast<double>(kResolutionScheduleScale_), 1.0 - progress));
}

int TrainingScheduleCalculator::CalculateTrainingLongSide(
    const domain::splat::OptimizationSettings& settings, const domain::frame::PinholeCamera& camera,
    int iteration) {
  const int long_side = static_cast<int>(std::max(camera.width(), camera.height()));
  const float scale = CalculateResolutionScale(settings, iteration);
  if (scale <= 1.0f) {
    return long_side;
  }
  const double scaled = static_cast<double>(long_side) / static_cast<double>(scale);
  const int quantized =
      static_cast<int>(std::lround(scaled / kLongSideQuantum_)) * kLongSideQuantum_;
  return std::clamp(quantized, kLongSideQuantum_, long_side);
}

bool TrainingScheduleCalculator::IsFullResolution(
    const domain::splat::OptimizationSettings& settings, int iteration) {
  return CalculateResolutionScale(settings, iteration) <= 1.0f;
}

int TrainingScheduleCalculator::CalculateActiveShDegree(
    const domain::splat::OptimizationSettings& settings, int sh_degree, int iteration) {
  return std::min(sh_degree, iteration / CalculateShDegreeInterval(settings));
}

int TrainingScheduleCalculator::CalculateShDegreeInterval(
    const domain::splat::OptimizationSettings& settings) {
  const int degree = std::max(1, settings.max_sh_degree());
  return std::max(1, settings.max_iterations() / (2 * degree));
}

}  // namespace phase::core::geometry
