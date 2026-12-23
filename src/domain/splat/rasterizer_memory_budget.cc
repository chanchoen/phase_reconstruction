#include "domain/splat/rasterizer_memory_budget.h"

namespace phase::domain::splat {

bool SplatRasterizerMemoryBudget::IsValid() const {
  return !covers_host_memory_ || bytes_ > 0;
}

std::size_t SplatRasterizerMemoryBudget::bytes() const {
  return bytes_;
}

void SplatRasterizerMemoryBudget::set_bytes(std::size_t bytes) {
  bytes_ = bytes;
}

bool SplatRasterizerMemoryBudget::covers_host_memory() const {
  return covers_host_memory_;
}

void SplatRasterizerMemoryBudget::set_covers_host_memory(bool covers_host_memory) {
  covers_host_memory_ = covers_host_memory;
}

std::size_t SplatRasterizerMemoryBudget::tile_entry_bytes_bound() const {
  return tile_entry_bytes_bound_;
}

void SplatRasterizerMemoryBudget::set_tile_entry_bytes_bound(std::size_t tile_entry_bytes_bound) {
  tile_entry_bytes_bound_ = tile_entry_bytes_bound;
}

}  // namespace phase::domain::splat
