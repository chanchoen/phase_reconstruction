#ifndef DOMAIN_CAPABILITY_AVAILABLE_MEMORY_H_
#define DOMAIN_CAPABILITY_AVAILABLE_MEMORY_H_

#include <cstdint>
#include <optional>

namespace phase::domain::capability {

class AvailableMemory {
 public:
  const std::optional<std::uint64_t>& ram_bytes() const;
  void set_ram_bytes(const std::optional<std::uint64_t>& ram_bytes);
  const std::optional<std::uint64_t>& vram_bytes() const;
  void set_vram_bytes(const std::optional<std::uint64_t>& vram_bytes);

 private:
  std::optional<std::uint64_t> ram_bytes_;
  std::optional<std::uint64_t> vram_bytes_;
};

}  // namespace phase::domain::capability

#endif  // DOMAIN_CAPABILITY_AVAILABLE_MEMORY_H_
