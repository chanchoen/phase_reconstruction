#include "infrastructure/onnx/inference_runtime_with_onnx_runtime.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include "onnx_test_support.h"

namespace phase::infrastructure::onnx {

TEST(InferenceRuntimeWithOnnxRuntime, NamesItsVersionAndProviders) {
  const InferenceRuntimeWithOnnxRuntime runtime;
  EXPECT_EQ(runtime.version(),
            std::string("onnxruntime ") + test_support::OnnxTestModel::kPinnedRuntimeVersion_);
  const std::vector<std::string> available = runtime.available_execution_providers();
  EXPECT_NE(std::find(available.begin(), available.end(), "cpu"), available.end());
#if defined(__APPLE__)
  EXPECT_NE(std::find(available.begin(), available.end(), "coreml"), available.end());
#endif
  EXPECT_EQ(runtime.default_execution_providers().back(), "cpu");
}

TEST(InferenceRuntimeWithOnnxRuntime, LoadsAndRunsThroughThePort) {
  InferenceRuntimeWithOnnxRuntime runtime;
  InferenceRuntime& port = runtime;
  const std::shared_ptr<InferenceSession> session =
      port.Load(test_support::IdentityModelPath(), {});
  ASSERT_NE(session, nullptr);
  EXPECT_EQ(session->execution_providers().back(), "cpu");
  EXPECT_EQ(session->metadata().at("phasetransition.model_id"), "identity");
  const std::vector<float> values = {4.0f, 3.0f, 2.0f, 1.0f};
  const std::vector<std::uint16_t> halves = {0x3C00, 0x3C00, 0x3C00, 0x3C00};
  const std::vector<std::int64_t> integers = {1, 2, 3};
  const std::vector<InferenceTensor> outputs =
      session->Run({{"values_f32", InferenceTensor::View<float>(values, {1, 4})},
                    {"values_f16", InferenceTensor::View<std::uint16_t>(halves, {2, 2})},
                    {"values_i64", InferenceTensor::View<std::int64_t>(integers, {3})}},
                   {"out_f32"});
  ASSERT_EQ(outputs.size(), 1u);
  const std::span<const float> result = outputs[0].values<float>();
  EXPECT_TRUE(std::equal(result.begin(), result.end(), values.begin(), values.end()));
}

TEST(InferenceRuntimeWithOnnxRuntime, LoadRejectsAMissingFile) {
  InferenceRuntimeWithOnnxRuntime runtime;
  EXPECT_THROW(runtime.Load("/nonexistent/model.onnx", {}), std::invalid_argument);
}

}  // namespace phase::infrastructure::onnx
