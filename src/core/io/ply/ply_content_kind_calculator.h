#ifndef CORE_IO_PLY_PLY_CONTENT_KIND_CALCULATOR_H_
#define CORE_IO_PLY_PLY_CONTENT_KIND_CALCULATOR_H_

#include "core/io/ply/ply_header_reader.h"

namespace phase::core::io {

enum class PlyContentKind { kSplats, kPoints, kUnsupported };

class PlyContentKindCalculator {
 public:
  static PlyContentKind Run(const PlyHeader& header);

 private:
  static bool HasScalar(const PlyElement& element, const char* name);
};

}  // namespace phase::core::io

#endif  // CORE_IO_PLY_PLY_CONTENT_KIND_CALCULATOR_H_
