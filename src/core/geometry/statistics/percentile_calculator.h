#ifndef CORE_GEOMETRY_STATISTICS_PERCENTILE_CALCULATOR_H_
#define CORE_GEOMETRY_STATISTICS_PERCENTILE_CALCULATOR_H_

#include <cstddef>
#include <vector>

namespace phase::core::geometry {

enum class PercentileRounding { kNearest, kFloor, kCeil };

enum class PercentilePrecision { kSingle, kDouble };

class PercentileRank {
 public:
  PercentileRounding rounding() const;
  void set_rounding(PercentileRounding rounding);
  PercentilePrecision precision() const;
  void set_precision(PercentilePrecision precision);

 private:
  PercentileRounding rounding_ = PercentileRounding::kNearest;
  PercentilePrecision precision_ = PercentilePrecision::kDouble;
};

class PercentileCalculator {
 public:
  static float Run(std::vector<float>* values, double fraction, const PercentileRank& rank);
  static std::size_t RankOf(std::size_t count, double fraction, const PercentileRank& rank);
  static float ValueAtRank(std::vector<float>* values, std::size_t rank);

 private:
  template <typename Real>
  static std::size_t RoundedRank(Real scaled_rank, PercentileRounding rounding);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STATISTICS_PERCENTILE_CALCULATOR_H_
