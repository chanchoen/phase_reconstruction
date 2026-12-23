#include "infrastructure/platform/posix/peak_memory_reader.h"

#include <sys/resource.h>

#include <algorithm>

#if defined(__APPLE__)
#include <mach/mach.h>
#endif

namespace phase::infrastructure::platform::posix {

std::size_t PeakMemoryReader::Run() {
  return std::max(ReadPeakResident(), ReadPeakFootprint());
}

std::size_t PeakMemoryReader::ReadPeakResident() {
  rusage usage{};
  if (getrusage(RUSAGE_SELF, &usage) != 0 || usage.ru_maxrss < 0) {
    return 0;
  }
#if defined(__APPLE__)
  return static_cast<std::size_t>(usage.ru_maxrss);
#else
  return static_cast<std::size_t>(usage.ru_maxrss) * kKibibyte_;
#endif
}

#if defined(__APPLE__)
std::size_t PeakMemoryReader::ReadPeakFootprint() {
  task_vm_info_data_t info{};
  mach_msg_type_number_t count = TASK_VM_INFO_COUNT;
  if (task_info(mach_task_self(), TASK_VM_INFO, reinterpret_cast<task_info_t>(&info), &count) !=
          KERN_SUCCESS ||
      count < TASK_VM_INFO_REV3_COUNT || info.ledger_phys_footprint_peak < 0) {
    return 0;
  }
  return static_cast<std::size_t>(info.ledger_phys_footprint_peak);
}
#else
std::size_t PeakMemoryReader::ReadPeakFootprint() {
  return 0;
}
#endif

}  // namespace phase::infrastructure::platform::posix
