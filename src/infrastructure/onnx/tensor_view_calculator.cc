#include "infrastructure/onnx/tensor_view_calculator.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <vector>

#include "infrastructure/onnx/onnx_element_type_converter.h"

namespace phase::infrastructure::onnx {

Ort::Value TensorViewCalculator::Run(const InferenceTensor& tensor, const Ort::MemoryInfo& memory) {
  const std::int64_t element_count = tensor.element_count();
  if (element_count < 0) {
    throw std::invalid_argument("A model input tensor cannot have a dynamic dimension.");
  }
  const std::size_t expected_bytes = static_cast<std::size_t>(element_count) *
                                     InferenceTensor::ElementByteSize(tensor.element_type());
  if (tensor.byte_size() != expected_bytes || (tensor.data() == nullptr && expected_bytes > 0)) {
    throw std::invalid_argument("The tensor's byte size does not match its shape.");
  }
  return Ort::Value::CreateTensor(memory, const_cast<void*>(tensor.data()), tensor.byte_size(),
                                  tensor.shape().data(), tensor.shape().size(),
                                  OnnxElementTypeConverter::Run(tensor.element_type()));
}

Ort::Value TensorViewCalculator::Run(const Ort::Value& tensor, const Ort::MemoryInfo& memory) {
  const Ort::TensorTypeAndShapeInfo info = tensor.GetTensorTypeAndShapeInfo();
  const ONNXTensorElementDataType element_type = info.GetElementType();
  const std::optional<InferenceElementType> engine_type =
      OnnxElementTypeConverter::Run(element_type);
  if (!engine_type.has_value()) {
    throw std::invalid_argument("The tensor's element type is not one the engine exchanges.");
  }
  const std::vector<std::int64_t> shape = info.GetShape();
  const std::size_t byte_size =
      info.GetElementCount() * InferenceTensor::ElementByteSize(*engine_type);
  return Ort::Value::CreateTensor(memory, const_cast<void*>(tensor.GetTensorRawData()), byte_size,
                                  shape.data(), shape.size(), element_type);
}

}  // namespace phase::infrastructure::onnx
