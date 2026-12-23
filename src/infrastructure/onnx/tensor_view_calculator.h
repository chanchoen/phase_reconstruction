#ifndef INFRASTRUCTURE_ONNX_TENSOR_VIEW_CALCULATOR_H_
#define INFRASTRUCTURE_ONNX_TENSOR_VIEW_CALCULATOR_H_

#include "wrapped_external/onnxruntime_include.h"

#include "infrastructure/onnx/inference_runtime.h"

namespace phase::infrastructure::onnx {

class TensorViewCalculator {
 public:
  static Ort::Value Run(const InferenceTensor& tensor, const Ort::MemoryInfo& memory);
  static Ort::Value Run(const Ort::Value& tensor, const Ort::MemoryInfo& memory);
};

}  // namespace phase::infrastructure::onnx

#endif  // INFRASTRUCTURE_ONNX_TENSOR_VIEW_CALCULATOR_H_
