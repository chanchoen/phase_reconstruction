#include "infrastructure/onnx/inference_session.h"

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace phase::infrastructure::onnx {

TEST(InferenceSession, TensorViewPointsAtTheCallersElements) {
  const std::vector<float> values = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f};
  const InferenceTensor tensor = InferenceTensor::View<float>(values, {2, 3});
  EXPECT_EQ(tensor.data(), static_cast<const void*>(values.data()));
  EXPECT_EQ(tensor.owner(), nullptr);
  EXPECT_EQ(tensor.byte_size(), 6 * sizeof(float));
  EXPECT_EQ(tensor.element_count(), 6);
  EXPECT_EQ(tensor.values<float>()[5], 6.0f);
}

TEST(InferenceSession, TensorOwnMovesTheElementsIn) {
  std::vector<std::int64_t> values = {7, 8, 9};
  const std::int64_t* storage = values.data();
  const InferenceTensor tensor = InferenceTensor::Own<std::int64_t>(std::move(values), {3});
  EXPECT_EQ(tensor.data(), static_cast<const void*>(storage));
  EXPECT_NE(tensor.owner(), nullptr);
  EXPECT_EQ(tensor.element_type(), InferenceElementType::kInt64);
  EXPECT_EQ(tensor.values<std::int64_t>()[2], 9);
}

TEST(InferenceSession, TensorMapsElementTypes) {
  EXPECT_EQ(InferenceTensor::ElementTypeOf<float>(), InferenceElementType::kFloat32);
  EXPECT_EQ(InferenceTensor::ElementTypeOf<std::uint16_t>(), InferenceElementType::kFloat16);
  EXPECT_EQ(InferenceTensor::ElementTypeOf<std::int64_t>(), InferenceElementType::kInt64);
  EXPECT_EQ(InferenceTensor::ElementTypeOf<bool>(), InferenceElementType::kBool);
  EXPECT_EQ(InferenceTensor::ElementByteSize(InferenceElementType::kFloat16), 2u);
  const std::array<bool, 2> mask = {true, false};
  EXPECT_EQ(InferenceTensor::View<bool>(mask, {1, 2}).values<bool>()[0], true);
}

TEST(InferenceSession, TensorRejectsMismatchedShapesAndTypes) {
  const std::vector<float> values = {1.0f, 2.0f, 3.0f};
  EXPECT_THROW(InferenceTensor::View<float>(values, {2, 2}), std::invalid_argument);
  EXPECT_THROW(InferenceTensor::View<float>(values, {-1, 3}), std::invalid_argument);
  const InferenceTensor tensor = InferenceTensor::View<float>(values, {3});
  EXPECT_THROW(tensor.values<std::int64_t>(), std::invalid_argument);
  EXPECT_EQ(InferenceTensor::ElementCount({2, -1}), -1);
  EXPECT_EQ(InferenceTensor::ElementCount({}), 1);
}

}  // namespace phase::infrastructure::onnx
