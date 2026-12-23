#include "infrastructure/onnx/onnx_element_type_converter.h"

#include <gtest/gtest.h>

#include <optional>

namespace phase::infrastructure::onnx {

TEST(OnnxElementTypeConverter, MapsEveryEngineElementTypeBothWays) {
  for (const InferenceElementType type :
       {InferenceElementType::kFloat32, InferenceElementType::kFloat16,
        InferenceElementType::kInt64, InferenceElementType::kBool}) {
    EXPECT_EQ(OnnxElementTypeConverter::Run(OnnxElementTypeConverter::Run(type)),
              std::optional<InferenceElementType>(type));
  }
  EXPECT_EQ(OnnxElementTypeConverter::Run(InferenceElementType::kFloat32),
            ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT);
  EXPECT_EQ(OnnxElementTypeConverter::Run(InferenceElementType::kFloat16),
            ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT16);
  EXPECT_EQ(OnnxElementTypeConverter::Run(InferenceElementType::kInt64),
            ONNX_TENSOR_ELEMENT_DATA_TYPE_INT64);
  EXPECT_EQ(OnnxElementTypeConverter::Run(InferenceElementType::kBool),
            ONNX_TENSOR_ELEMENT_DATA_TYPE_BOOL);
}

TEST(OnnxElementTypeConverter, AnOnnxTypeTheEngineDoesNotUseHasNoEngineType) {
  EXPECT_FALSE(OnnxElementTypeConverter::Run(ONNX_TENSOR_ELEMENT_DATA_TYPE_DOUBLE).has_value());
  EXPECT_FALSE(OnnxElementTypeConverter::Run(ONNX_TENSOR_ELEMENT_DATA_TYPE_UINT8).has_value());
  EXPECT_FALSE(OnnxElementTypeConverter::Run(ONNX_TENSOR_ELEMENT_DATA_TYPE_UNDEFINED).has_value());
}

}  // namespace phase::infrastructure::onnx
