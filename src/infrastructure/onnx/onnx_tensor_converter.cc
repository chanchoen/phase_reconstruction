#include "infrastructure/onnx/onnx_tensor_converter.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>

#include "infrastructure/onnx/onnx_element_type_converter.h"

namespace phase::infrastructure::onnx {

InferenceTensor OnnxTensorConverter::Run(Ort::Value value) {
  if (!value.IsTensor()) {
    throw std::invalid_argument("The model output is not a tensor.");
  }
  const Ort::TensorTypeAndShapeInfo info = value.GetTensorTypeAndShapeInfo();
  const std::optional<InferenceElementType> element_type =
      OnnxElementTypeConverter::Run(info.GetElementType());
  if (!element_type.has_value()) {
    throw std::invalid_argument("The model output's element type is not one the engine exchanges.");
  }
  InferenceTensor tensor;
  tensor.set_element_type(*element_type);
  tensor.set_shape(info.GetShape());
  tensor.set_byte_size(info.GetElementCount() * InferenceTensor::ElementByteSize(*element_type));
  std::shared_ptr<Ort::Value> owner = std::make_shared<Ort::Value>(std::move(value));
  tensor.set_data(owner->GetTensorRawData());
  tensor.set_owner(std::move(owner));
  return tensor;
}

}  // namespace phase::infrastructure::onnx
