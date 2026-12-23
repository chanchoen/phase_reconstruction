#include "infrastructure/onnx/onnx_tensor_converter.h"

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <vector>

namespace phase::infrastructure::onnx {

TEST(OnnxTensorConverter, HandsTheValuesBufferOverWithoutCopying) {
  Ort::AllocatorWithDefaultOptions allocator;
  const std::array<std::int64_t, 2> shape = {2, 2};
  Ort::Value value = Ort::Value::CreateTensor<std::int64_t>(allocator, shape.data(), shape.size());
  std::int64_t* elements = value.GetTensorMutableData<std::int64_t>();
  for (std::int64_t index = 0; index < 4; ++index) {
    elements[index] = index * 10;
  }
  const void* buffer = value.GetTensorRawData();
  const InferenceTensor tensor = OnnxTensorConverter::Run(std::move(value));
  EXPECT_EQ(tensor.data(), buffer);
  EXPECT_NE(tensor.owner(), nullptr);
  EXPECT_EQ(tensor.element_type(), InferenceElementType::kInt64);
  EXPECT_EQ(tensor.shape(), (std::vector<std::int64_t>{2, 2}));
  const std::span<const std::int64_t> values = tensor.values<std::int64_t>();
  EXPECT_EQ(values.size(), 4u);
  EXPECT_EQ(values[3], 30);
}

TEST(OnnxTensorConverter, RejectsElementTypesTheEngineDoesNotExchange) {
  Ort::AllocatorWithDefaultOptions allocator;
  const std::array<std::int64_t, 1> shape = {3};
  Ort::Value value = Ort::Value::CreateTensor<std::int32_t>(allocator, shape.data(), shape.size());
  EXPECT_THROW(OnnxTensorConverter::Run(std::move(value)), std::invalid_argument);
}

}  // namespace phase::infrastructure::onnx
