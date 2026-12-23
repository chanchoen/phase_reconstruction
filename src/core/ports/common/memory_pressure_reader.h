#ifndef CORE_PORTS_COMMON_MEMORY_PRESSURE_READER_H_
#define CORE_PORTS_COMMON_MEMORY_PRESSURE_READER_H_

#include "domain/capability/memory_pressure.h"

namespace phase::core::ports {

class MemoryPressureReader {
 public:
  virtual ~MemoryPressureReader() = default;

  virtual domain::capability::MemoryPressure Read() = 0;

 protected:
  MemoryPressureReader() = default;
  MemoryPressureReader(const MemoryPressureReader&) = default;
  MemoryPressureReader& operator=(const MemoryPressureReader&) = default;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_COMMON_MEMORY_PRESSURE_READER_H_
