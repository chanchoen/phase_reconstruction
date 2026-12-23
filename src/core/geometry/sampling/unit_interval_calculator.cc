#include "core/geometry/sampling/unit_interval_calculator.h"

namespace phase::core::geometry {

float UnitIntervalCalculator::Run(std::uint32_t random_bits) {
  return static_cast<float>(random_bits >> kDroppedBits_) * kMantissaScale_;
}

}  // namespace phase::core::geometry
