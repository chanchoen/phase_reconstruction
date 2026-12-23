#ifndef INFRASTRUCTURE_PLATFORM_WINDOWS_SYSTEM_MEMORY_READER_H_
#define INFRASTRUCTURE_PLATFORM_WINDOWS_SYSTEM_MEMORY_READER_H_

#include <cstdint>
#include <optional>

#include "domain/capability/available_memory.h"

namespace phase::infrastructure::platform::windows {

class SystemMemoryReader {
 public:
  static domain::capability::AvailableMemory Run();

 private:
  static std::optional<std::uint64_t> ReadAvailableRam();
  static std::optional<std::uint64_t> ReadAvailableVram();
};

}  // namespace phase::infrastructure::platform::windows

#endif  // INFRASTRUCTURE_PLATFORM_WINDOWS_SYSTEM_MEMORY_READER_H_
