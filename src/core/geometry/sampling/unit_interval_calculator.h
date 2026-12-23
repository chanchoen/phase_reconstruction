#ifndef CORE_GEOMETRY_SAMPLING_UNIT_INTERVAL_CALCULATOR_H_
#define CORE_GEOMETRY_SAMPLING_UNIT_INTERVAL_CALCULATOR_H_

#include <cstdint>

namespace phase::core::geometry {

class UnitIntervalCalculator {
 public:
  static float Run(std::uint32_t random_bits);

 private:
  static constexpr int kDroppedBits_ = 8;
  static constexpr float kMantissaScale_ = 1.0f / 16777216.0f;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SAMPLING_UNIT_INTERVAL_CALCULATOR_H_
