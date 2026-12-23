#ifndef CORE_IO_LABEL_RASTERIZATION_INPUT_FAILURE_TEXT_CONVERTER_H_
#define CORE_IO_LABEL_RASTERIZATION_INPUT_FAILURE_TEXT_CONVERTER_H_

#include <string>

#include "core/geometry/splatting/rasterization_input_validator.h"

namespace phase::core::io {

class RasterizationInputFailureTextConverter {
 public:
  static std::string Run(geometry::RasterizationInputFailure failure);
};

}  // namespace phase::core::io

#endif  // CORE_IO_LABEL_RASTERIZATION_INPUT_FAILURE_TEXT_CONVERTER_H_
