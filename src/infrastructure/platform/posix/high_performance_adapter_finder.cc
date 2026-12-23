#include "infrastructure/platform/posix/high_performance_adapter_finder.h"

namespace phase::infrastructure::platform::posix {

GpuAdapter HighPerformanceAdapterFinder::Run() {
  return {};
}

int GpuAdapter::enumeration_index() const {
  return enumeration_index_;
}

void GpuAdapter::set_enumeration_index(int enumeration_index) {
  enumeration_index_ = enumeration_index;
}

const std::string& GpuAdapter::description() const {
  return description_;
}

void GpuAdapter::set_description(const std::string& description) {
  description_ = description;
}

}  // namespace phase::infrastructure::platform::posix
