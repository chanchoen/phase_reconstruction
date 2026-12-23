#include "infrastructure/onnx/onnx_model_fingerprint_calculator.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <map>
#include <memory>
#include <string>

#include "infrastructure/onnx/inference_session_with_onnx_runtime.h"
#include "onnx_test_support.h"

namespace phase::infrastructure::onnx {

struct OnnxModelFingerprintCalculatorTest {
  static inline const std::map<std::string, std::string> kIdentityMetadata_ = {
      {"phasetransition.contract_version", "test-1"},
      {"phasetransition.model_id", "identity"}};
};

TEST(OnnxModelFingerprintCalculator, IsAStableTextOverTheFileMetadataAndRuntime) {
  const std::string expected = std::string(
                                   "{\"export_contract_version\":\"test-1\",\"id\":\"identity\","
                                   "\"runtime\":\"onnxruntime 1.20.1\",\"weights_blake3\":\"") +
                               test_support::OnnxTestModel::kIdentityModelBlake3_ + "\"}";
  const std::string first = OnnxModelFingerprintCalculator::Run(
      test_support::OnnxTestModel::kIdentityModelBlake3_,
      OnnxModelFingerprintCalculatorTest::kIdentityMetadata_, "1.20.1");
  EXPECT_EQ(first, expected);
  EXPECT_EQ(OnnxModelFingerprintCalculator::Run(
                test_support::OnnxTestModel::kIdentityModelBlake3_,
                OnnxModelFingerprintCalculatorTest::kIdentityMetadata_, "1.20.1"),
            first);
}

TEST(OnnxModelFingerprintCalculator, ChangesWithTheRuntimeVersionAndTheContract) {
  const std::string base = OnnxModelFingerprintCalculator::Run(
      test_support::OnnxTestModel::kIdentityModelBlake3_,
      OnnxModelFingerprintCalculatorTest::kIdentityMetadata_, "1.20.1");
  EXPECT_NE(OnnxModelFingerprintCalculator::Run(
                test_support::OnnxTestModel::kIdentityModelBlake3_,
                OnnxModelFingerprintCalculatorTest::kIdentityMetadata_, "1.22.0"),
            base);
  std::map<std::string, std::string> other_contract =
      OnnxModelFingerprintCalculatorTest::kIdentityMetadata_;
  other_contract["phasetransition.contract_version"] = "test-2";
  EXPECT_NE(OnnxModelFingerprintCalculator::Run(test_support::OnnxTestModel::kIdentityModelBlake3_,
                                                other_contract, "1.20.1"),
            base);
}

TEST(OnnxModelFingerprintCalculator, EscapesMetadataAndLeavesMissingKeysEmpty) {
  const std::string fingerprint =
      OnnxModelFingerprintCalculator::Run(test_support::OnnxTestModel::kIdentityModelBlake3_,
                                          {{"phasetransition.model_id", "a\"b\\c"}}, "1.20.1");
  EXPECT_NE(fingerprint.find("\"export_contract_version\":\"\""), std::string::npos);
  EXPECT_NE(fingerprint.find("\"id\":\"a\\\"b\\\\c\""), std::string::npos);
}

TEST(OnnxModelFingerprintCalculator, IsWhatTheSessionReportsWhicheverProvidersRun) {
  InferenceSessionOptions cpu_only;
  cpu_only.set_execution_providers({"cpu"});
  InferenceSessionOptions platform_default;
  const std::shared_ptr<OnnxEnvironment> environment =
      std::make_shared<OnnxEnvironment>(OnnxEnvironmentSettings{});
  ModelFileHashReader hash_reader{std::filesystem::path()};
  const InferenceSessionWithOnnxRuntime cpu_session(environment, hash_reader,
                                                    test_support::IdentityModelPath(), cpu_only);
  const InferenceSessionWithOnnxRuntime default_session(
      environment, hash_reader, test_support::IdentityModelPath(), platform_default);
  EXPECT_EQ(
      cpu_session.model_fingerprint(),
      OnnxModelFingerprintCalculator::Run(test_support::OnnxTestModel::kIdentityModelBlake3_,
                                          OnnxModelFingerprintCalculatorTest::kIdentityMetadata_,
                                          test_support::OnnxTestModel::kPinnedRuntimeVersion_));
  EXPECT_EQ(default_session.model_fingerprint(), cpu_session.model_fingerprint());
}

}  // namespace phase::infrastructure::onnx
