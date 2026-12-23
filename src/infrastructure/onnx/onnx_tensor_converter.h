#ifndef INFRASTRUCTURE_ONNX_ONNX_TENSOR_CONVERTER_H_
#define INFRASTRUCTURE_ONNX_ONNX_TENSOR_CONVERTER_H_

#include "wrapped_external/onnxruntime_include.h"

#include "infrastructure/onnx/inference_runtime.h"

namespace phase::infrastructure::onnx {

class OnnxTensorConverter {
 public:
  static InferenceTensor Run(Ort::Value value);
};

}  // namespace phase::infrastructure::onnx

#endif  // INFRASTRUCTURE_ONNX_ONNX_TENSOR_CONVERTER_H_
