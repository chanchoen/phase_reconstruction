#ifndef TEST_UNIT_INFRASTRUCTURE_ONNX_ONNX_TEST_SUPPORT_H_
#define TEST_UNIT_INFRASTRUCTURE_ONNX_ONNX_TEST_SUPPORT_H_

#include <filesystem>

namespace phase::infrastructure::onnx::test_support {

inline std::filesystem::path IdentityModelPath() {
  return std::filesystem::path(__FILE__).parent_path() / "../../../fixtures/onnx/identity.onnx";
}

inline std::filesystem::path MatMulAddModelPath() {
  return std::filesystem::path(__FILE__).parent_path() / "../../../fixtures/onnx/matmul_add.onnx";
}

struct OnnxTestModel {
  static constexpr const char* kPinnedRuntimeVersion_ = PHASE_ONNXRUNTIME_VERSION;
  static constexpr const char* kIdentityModelBlake3_ =
      "56d02663f96875a08561822158a1139a7188742ebb4420ba48b295dea456497e";
};

}  // namespace phase::infrastructure::onnx::test_support

#endif  // TEST_UNIT_INFRASTRUCTURE_ONNX_ONNX_TEST_SUPPORT_H_
