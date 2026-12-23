#include "core/module/reconstruction/training/optimization_memory_state.h"

namespace phase::core::module {

const domain::splat::SplatRasterizerMemoryBudget& OptimizationMemoryState::budget() const {
  return budget_;
}

domain::splat::SplatRasterizerMemoryBudget& OptimizationMemoryState::budget() {
  return budget_;
}

void OptimizationMemoryState::set_budget(const domain::splat::SplatRasterizerMemoryBudget& budget) {
  budget_ = budget;
}

const geometry::OptimizationMemoryBackend& OptimizationMemoryState::backend() const {
  return backend_;
}

geometry::OptimizationMemoryBackend& OptimizationMemoryState::backend() {
  return backend_;
}

void OptimizationMemoryState::set_backend(const geometry::OptimizationMemoryBackend& backend) {
  backend_ = backend;
}

bool OptimizationMemoryState::is_growth_memory_warned() const {
  return is_growth_memory_warned_;
}

void OptimizationMemoryState::set_is_growth_memory_warned(bool is_growth_memory_warned) {
  is_growth_memory_warned_ = is_growth_memory_warned;
}

std::size_t OptimizationMemoryState::growth_suggested_count() const {
  return growth_suggested_count_;
}

void OptimizationMemoryState::set_growth_suggested_count(std::size_t growth_suggested_count) {
  growth_suggested_count_ = growth_suggested_count;
}

std::size_t OptimizationMemoryState::memory_cap_count() const {
  return memory_cap_count_;
}

void OptimizationMemoryState::set_memory_cap_count(std::size_t memory_cap_count) {
  memory_cap_count_ = memory_cap_count;
}

const std::vector<std::string>& OptimizationMemoryState::growth_warnings() const {
  return growth_warnings_;
}

std::vector<std::string>& OptimizationMemoryState::growth_warnings() {
  return growth_warnings_;
}

void OptimizationMemoryState::set_growth_warnings(const std::vector<std::string>& growth_warnings) {
  growth_warnings_ = growth_warnings;
}

}  // namespace phase::core::module
