#ifndef INFRASTRUCTURE_PLATFORM_POSIX_SYSTEM_MEMORY_READER_H_
#define INFRASTRUCTURE_PLATFORM_POSIX_SYSTEM_MEMORY_READER_H_

#include <cstdint>
#include <optional>

#include "domain/capability/available_memory.h"

namespace phase::infrastructure::platform::posix {

class SystemMemoryReader {
 public:
  static domain::capability::AvailableMemory Run();

 private:
  static std::optional<std::uint64_t> ReadAvailableRam();

  static constexpr const char* kMemoryInfoPath_ = "/proc/meminfo";
  static constexpr const char* kAvailableField_ = "MemAvailable:";
  static constexpr std::uint64_t kKibibyte_ = 1024;
};

}  // namespace phase::infrastructure::platform::posix

#endif  // INFRASTRUCTURE_PLATFORM_POSIX_SYSTEM_MEMORY_READER_H_
