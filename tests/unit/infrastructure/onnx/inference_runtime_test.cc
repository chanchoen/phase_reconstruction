#include "infrastructure/onnx/inference_runtime.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace phase::infrastructure::onnx {

TEST(InferenceSessionOptionsTest, KeepsTheValuesItIsGiven) {
  InferenceSessionOptions value;
  value.set_execution_providers(std::vector<std::string>{"a"});
  EXPECT_EQ(value.execution_providers(), std::vector<std::string>{"a"});
  value.set_intra_op_threads(7);
  EXPECT_EQ(value.intra_op_threads(), 7);
  value.set_is_graph_fusion(true);
  EXPECT_EQ(value.is_graph_fusion(), true);
  value.set_is_quantized_weight_folding(true);
  EXPECT_EQ(value.is_quantized_weight_folding(), true);
  EXPECT_TRUE(value.is_coreml_matmul_add_fusion());
  value.set_is_coreml_matmul_add_fusion(false);
  EXPECT_FALSE(value.is_coreml_matmul_add_fusion());
  EXPECT_TRUE(value.fixed_dimensions().empty());
  value.fixed_dimensions()["views"] = 8;
  EXPECT_EQ(value.fixed_dimensions().at("views"), 8);
  value.set_fixed_dimensions({{"height", 378}});
  EXPECT_EQ(value.fixed_dimensions(), (std::map<std::string, std::int64_t>{{"height", 378}}));
}

}  // namespace phase::infrastructure::onnx
