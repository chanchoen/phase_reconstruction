#include "domain/capability/available_memory.h"

namespace phase::domain::capability {

const std::optional<std::uint64_t>& AvailableMemory::ram_bytes() const {
  return ram_bytes_;
}

void AvailableMemory::set_ram_bytes(const std::optional<std::uint64_t>& ram_bytes) {
  ram_bytes_ = ram_bytes;
}

const std::optional<std::uint64_t>& AvailableMemory::vram_bytes() const {
  return vram_bytes_;
}

void AvailableMemory::set_vram_bytes(const std::optional<std::uint64_t>& vram_bytes) {
  vram_bytes_ = vram_bytes;
}

}  // namespace phase::domain::capability
