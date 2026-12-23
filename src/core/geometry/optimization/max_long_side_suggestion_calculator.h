#ifndef CORE_GEOMETRY_OPTIMIZATION_MAX_LONG_SIDE_SUGGESTION_CALCULATOR_H_
#define CORE_GEOMETRY_OPTIMIZATION_MAX_LONG_SIDE_SUGGESTION_CALCULATOR_H_

#include <array>
#include <cstddef>
#include <utility>
#include <vector>

#include "domain/splat/rasterizer_memory_budget.h"

namespace phase::core::geometry {

class MaxLongSideSuggestion {
 public:
  std::size_t required_bytes() const;
  void set_required_bytes(std::size_t required_bytes);
  bool fits() const;
  void set_fits(bool fits);
  int suggested_max_long_side() const;
  void set_suggested_max_long_side(int suggested_max_long_side);

 private:
  std::size_t required_bytes_ = 0;
  bool fits_ = true;
  int suggested_max_long_side_ = 0;
};

class MaxLongSideSuggestionCalculator {
 public:
  static MaxLongSideSuggestion Run(const std::vector<std::pair<int, int>>& source_sizes,
                                   int max_long_side, std::size_t gaussian_count, int sh_degree,
                                   std::size_t view_cache_budget_bytes,
                                   const domain::splat::SplatRasterizerMemoryBudget& budget);

  static constexpr std::array<int, 2> kLongSides_ = {640, 480};

 private:
  static constexpr std::size_t kMaxGaussianCount_ = std::size_t{1} << 30;
  static std::size_t RequiredBytes(const std::vector<std::pair<int, int>>& source_sizes,
                                   int max_long_side, std::size_t gaussian_count, int sh_degree,
                                   std::size_t view_cache_budget_bytes,
                                   const domain::splat::SplatRasterizerMemoryBudget& budget);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_OPTIMIZATION_MAX_LONG_SIDE_SUGGESTION_CALCULATOR_H_
