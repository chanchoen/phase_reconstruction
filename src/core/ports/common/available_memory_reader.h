#ifndef CORE_PORTS_COMMON_AVAILABLE_MEMORY_READER_H_
#define CORE_PORTS_COMMON_AVAILABLE_MEMORY_READER_H_

#include "domain/capability/available_memory.h"

namespace phase::core::ports {

class AvailableMemoryReader {
 public:
  virtual ~AvailableMemoryReader() = default;

  virtual domain::capability::AvailableMemory Read() = 0;

 protected:
  AvailableMemoryReader() = default;
  AvailableMemoryReader(const AvailableMemoryReader&) = default;
  AvailableMemoryReader& operator=(const AvailableMemoryReader&) = default;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_COMMON_AVAILABLE_MEMORY_READER_H_
