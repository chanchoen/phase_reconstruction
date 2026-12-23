#include "infrastructure/onnx/tensor_view_calculator.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <stdexcept>
#include <vector>

namespace phase::infrastructure::onnx {

static Ort::MemoryInfo CpuMemory() {
  return Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
}

TEST(TensorViewCalculator, ViewsAnEngineTensorWithoutCopying) {
  const std::vector<float> values = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f};
  const Ort::Value view =
      TensorViewCalculator::Run(InferenceTensor::View<float>(values, {2, 3}), CpuMemory());
  EXPECT_EQ(view.GetTensorRawData(), static_cast<const void*>(values.data()));
  EXPECT_EQ(view.GetTensorTypeAndShapeInfo().GetElementType(), ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT);
  EXPECT_EQ(view.GetTensorTypeAndShapeInfo().GetShape(), (std::vector<std::int64_t>{2, 3}));
}

TEST(TensorViewCalculator, ViewsAnotherValueWithoutCopying) {
  const std::vector<std::uint16_t> halves = {0x3C00, 0x4000};
  const Ort::MemoryInfo memory = CpuMemory();
  const Ort::Value source =
      TensorViewCalculator::Run(InferenceTensor::View<std::uint16_t>(halves, {2}), memory);
  const Ort::Value view = TensorViewCalculator::Run(source, memory);
  EXPECT_EQ(view.GetTensorRawData(), source.GetTensorRawData());
  EXPECT_EQ(view.GetTensorTypeAndShapeInfo().GetElementType(),
            ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT16);
}

TEST(TensorViewCalculator, RejectsDynamicShapesAndMismatchedSizes) {
  const std::vector<float> values = {1.0f, 2.0f};
  InferenceTensor dynamic = InferenceTensor::View<float>(values, {2});
  dynamic.set_shape({-1});
  EXPECT_THROW(TensorViewCalculator::Run(dynamic, CpuMemory()), std::invalid_argument);
  InferenceTensor mismatched = InferenceTensor::View<float>(values, {2});
  mismatched.set_shape({3});
  EXPECT_THROW(TensorViewCalculator::Run(mismatched, CpuMemory()), std::invalid_argument);
}

}  // namespace phase::infrastructure::onnx
