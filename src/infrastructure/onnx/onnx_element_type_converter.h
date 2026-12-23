#ifndef INFRASTRUCTURE_ONNX_ONNX_ELEMENT_TYPE_CONVERTER_H_
#define INFRASTRUCTURE_ONNX_ONNX_ELEMENT_TYPE_CONVERTER_H_

#include <optional>

#include "wrapped_external/onnxruntime_include.h"

#include "infrastructure/onnx/inference_runtime.h"

namespace phase::infrastructure::onnx {

class OnnxElementTypeConverter {
 public:
  static ONNXTensorElementDataType Run(InferenceElementType element_type);
  static std::optional<InferenceElementType> Run(ONNXTensorElementDataType element_type);
};

}  // namespace phase::infrastructure::onnx

#endif  // INFRASTRUCTURE_ONNX_ONNX_ELEMENT_TYPE_CONVERTER_H_
