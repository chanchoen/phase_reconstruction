#ifndef INFRASTRUCTURE_PLATFORM_POSIX_PEAK_MEMORY_READER_H_
#define INFRASTRUCTURE_PLATFORM_POSIX_PEAK_MEMORY_READER_H_

#include <cstddef>

namespace phase::infrastructure::platform::posix {

class PeakMemoryReader {
 public:
  static std::size_t Run();

 private:
  static constexpr std::size_t kKibibyte_ = 1024;

  static std::size_t ReadPeakResident();
  static std::size_t ReadPeakFootprint();
};

}  // namespace phase::infrastructure::platform::posix

#endif  // INFRASTRUCTURE_PLATFORM_POSIX_PEAK_MEMORY_READER_H_
