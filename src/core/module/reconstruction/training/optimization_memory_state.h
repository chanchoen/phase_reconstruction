#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_OPTIMIZATION_MEMORY_STATE_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_OPTIMIZATION_MEMORY_STATE_H_

#include <cstddef>
#include <string>
#include <vector>

#include "core/geometry/optimization/optimization_memory_estimate_calculator.h"
#include "domain/splat/rasterizer_memory_budget.h"

namespace phase::core::module {

class OptimizationMemoryState {
 public:
  const domain::splat::SplatRasterizerMemoryBudget& budget() const;
  domain::splat::SplatRasterizerMemoryBudget& budget();
  void set_budget(const domain::splat::SplatRasterizerMemoryBudget& budget);
  const geometry::OptimizationMemoryBackend& backend() const;
  geometry::OptimizationMemoryBackend& backend();
  void set_backend(const geometry::OptimizationMemoryBackend& backend);
  bool is_growth_memory_warned() const;
  void set_is_growth_memory_warned(bool is_growth_memory_warned);
  std::size_t growth_suggested_count() const;
  void set_growth_suggested_count(std::size_t growth_suggested_count);
  std::size_t memory_cap_count() const;
  void set_memory_cap_count(std::size_t memory_cap_count);
  const std::vector<std::string>& growth_warnings() const;
  std::vector<std::string>& growth_warnings();
  void set_growth_warnings(const std::vector<std::string>& growth_warnings);

 private:
  domain::splat::SplatRasterizerMemoryBudget budget_;
  geometry::OptimizationMemoryBackend backend_;
  bool is_growth_memory_warned_ = false;
  std::size_t growth_suggested_count_ = 0;
  std::size_t memory_cap_count_ = 0;
  std::vector<std::string> growth_warnings_;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_OPTIMIZATION_MEMORY_STATE_H_
