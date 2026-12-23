#include "infrastructure/onnx/onnx_element_type_converter.h"

namespace phase::infrastructure::onnx {

ONNXTensorElementDataType OnnxElementTypeConverter::Run(InferenceElementType element_type) {
  switch (element_type) {
    case InferenceElementType::kFloat32:
      return ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT;
    case InferenceElementType::kFloat16:
      return ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT16;
    case InferenceElementType::kInt64:
      return ONNX_TENSOR_ELEMENT_DATA_TYPE_INT64;
    case InferenceElementType::kBool:
      return ONNX_TENSOR_ELEMENT_DATA_TYPE_BOOL;
  }
  return ONNX_TENSOR_ELEMENT_DATA_TYPE_UNDEFINED;
}

std::optional<InferenceElementType> OnnxElementTypeConverter::Run(
    ONNXTensorElementDataType element_type) {
  switch (element_type) {
    case ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT:
      return InferenceElementType::kFloat32;
    case ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT16:
      return InferenceElementType::kFloat16;
    case ONNX_TENSOR_ELEMENT_DATA_TYPE_INT64:
      return InferenceElementType::kInt64;
    case ONNX_TENSOR_ELEMENT_DATA_TYPE_BOOL:
      return InferenceElementType::kBool;
    default:
      return std::nullopt;
  }
}

}  // namespace phase::infrastructure::onnx
