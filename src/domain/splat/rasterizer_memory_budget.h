#ifndef DOMAIN_SPLAT_RASTERIZER_MEMORY_BUDGET_H_
#define DOMAIN_SPLAT_RASTERIZER_MEMORY_BUDGET_H_

#include <cstddef>

namespace phase::domain::splat {

class SplatRasterizerMemoryBudget {
 public:
  bool IsValid() const;

  std::size_t bytes() const;
  void set_bytes(std::size_t bytes);
  bool covers_host_memory() const;
  void set_covers_host_memory(bool covers_host_memory);
  std::size_t tile_entry_bytes_bound() const;
  void set_tile_entry_bytes_bound(std::size_t tile_entry_bytes_bound);

 private:
  std::size_t bytes_ = 0;
  bool covers_host_memory_ = false;
  std::size_t tile_entry_bytes_bound_ = 0;
};

}  // namespace phase::domain::splat

#endif  // DOMAIN_SPLAT_RASTERIZER_MEMORY_BUDGET_H_
