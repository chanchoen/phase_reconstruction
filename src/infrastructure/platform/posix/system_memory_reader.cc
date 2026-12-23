#include "infrastructure/platform/posix/system_memory_reader.h"

#include <unistd.h>

#include <fstream>
#include <sstream>
#include <string>

#if defined(__APPLE__)
#include <mach/mach.h>
#endif

namespace phase::infrastructure::platform::posix {

domain::capability::AvailableMemory SystemMemoryReader::Run() {
  domain::capability::AvailableMemory memory;
  memory.set_ram_bytes(ReadAvailableRam());
  return memory;
}

#if defined(__APPLE__)
std::optional<std::uint64_t> SystemMemoryReader::ReadAvailableRam() {
  vm_statistics64_data_t statistics{};
  mach_msg_type_number_t count = HOST_VM_INFO64_COUNT;
  const mach_port_t host = mach_host_self();
  const kern_return_t result =
      host_statistics64(host, HOST_VM_INFO64, reinterpret_cast<host_info64_t>(&statistics), &count);
  mach_port_deallocate(mach_task_self(), host);
  const long page_size = sysconf(_SC_PAGESIZE);
  if (result != KERN_SUCCESS || page_size <= 0) {
    return std::nullopt;
  }
  const std::uint64_t pages = static_cast<std::uint64_t>(statistics.free_count) +
                              statistics.inactive_count + statistics.speculative_count;
  return pages * static_cast<std::uint64_t>(page_size);
}
#else
std::optional<std::uint64_t> SystemMemoryReader::ReadAvailableRam() {
  std::ifstream file(kMemoryInfoPath_);
  std::string line;
  while (std::getline(file, line)) {
    std::istringstream fields(line);
    std::string field;
    std::uint64_t kibibytes = 0;
    if (fields >> field >> kibibytes && field == kAvailableField_) {
      return kibibytes * kKibibyte_;
    }
  }
  return std::nullopt;
}
#endif

}  // namespace phase::infrastructure::platform::posix
