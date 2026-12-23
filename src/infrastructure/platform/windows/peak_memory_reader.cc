#include "infrastructure/platform/windows/peak_memory_reader.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <psapi.h>

namespace phase::infrastructure::platform::windows {

std::size_t PeakMemoryReader::Run() {
  PROCESS_MEMORY_COUNTERS counters{};
  counters.cb = sizeof(counters);
  if (GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters)) == 0) {
    return 0;
  }
  return static_cast<std::size_t>(counters.PeakWorkingSetSize);
}

}  // namespace phase::infrastructure::platform::windows
