#ifndef CORE_IO_PLY_SPLAT_PLY_READABILITY_CALCULATOR_H_
#define CORE_IO_PLY_SPLAT_PLY_READABILITY_CALCULATOR_H_

#include <cstdint>

#include "core/io/ply/ply_header_reader.h"

namespace phase::core::io {

class SplatPlyReadabilityCalculator {
 public:
  static bool Run(const PlyHeader& header, std::uintmax_t file_size);

 private:
  static bool IsShRestCount(std::size_t rest_count);
  static bool HasScalar(const PlyElement& element, const char* name);
};

}  // namespace phase::core::io

#endif  // CORE_IO_PLY_SPLAT_PLY_READABILITY_CALCULATOR_H_
