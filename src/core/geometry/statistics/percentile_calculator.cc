#include "core/geometry/statistics/percentile_calculator.h"

#include <algorithm>
#include <cmath>

namespace phase::core::geometry {

PercentileRounding PercentileRank::rounding() const {
  return rounding_;
}

void PercentileRank::set_rounding(PercentileRounding rounding) {
  rounding_ = rounding;
}

PercentilePrecision PercentileRank::precision() const {
  return precision_;
}

void PercentileRank::set_precision(PercentilePrecision precision) {
  precision_ = precision;
}

float PercentileCalculator::Run(std::vector<float>* values, double fraction,
                                const PercentileRank& rank) {
  if (values->empty()) {
    return 0.0f;
  }
  return ValueAtRank(values, RankOf(values->size(), fraction, rank));
}

std::size_t PercentileCalculator::RankOf(std::size_t count, double fraction,
                                         const PercentileRank& rank) {
  if (count == 0) {
    return 0;
  }
  const std::size_t last = count - 1;
  if (rank.precision() == PercentilePrecision::kSingle) {
    return RoundedRank(
        std::clamp(static_cast<float>(fraction), 0.0f, 1.0f) * static_cast<float>(last),
        rank.rounding());
  }
  return RoundedRank(std::clamp(fraction, 0.0, 1.0) * static_cast<double>(last), rank.rounding());
}

float PercentileCalculator::ValueAtRank(std::vector<float>* values, std::size_t rank) {
  std::nth_element(values->begin(), values->begin() + static_cast<std::ptrdiff_t>(rank),
                   values->end());
  return (*values)[rank];
}

template <typename Real>
std::size_t PercentileCalculator::RoundedRank(Real scaled_rank, PercentileRounding rounding) {
  switch (rounding) {
    case PercentileRounding::kFloor:
      return static_cast<std::size_t>(std::floor(scaled_rank));
    case PercentileRounding::kCeil:
      return static_cast<std::size_t>(std::ceil(scaled_rank));
    case PercentileRounding::kNearest:
      break;
  }
  return static_cast<std::size_t>(std::lround(scaled_rank));
}

}  // namespace phase::core::geometry
