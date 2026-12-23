#ifndef INFRASTRUCTURE_PLATFORM_WINDOWS_PEAK_MEMORY_READER_H_
#define INFRASTRUCTURE_PLATFORM_WINDOWS_PEAK_MEMORY_READER_H_

#include <cstddef>

namespace phase::infrastructure::platform::windows {

class PeakMemoryReader {
 public:
  static std::size_t Run();
};

}  // namespace phase::infrastructure::platform::windows

#endif  // INFRASTRUCTURE_PLATFORM_WINDOWS_PEAK_MEMORY_READER_H_
