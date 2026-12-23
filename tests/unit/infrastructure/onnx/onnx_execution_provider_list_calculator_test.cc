#include "infrastructure/onnx/onnx_execution_provider_list_calculator.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace phase::infrastructure::onnx {

struct OnnxExecutionProviderListCalculatorTest {
  static inline const std::vector<std::string> kMacProviders_ = {"CoreMLExecutionProvider",
                                                                 "CPUExecutionProvider"};
  static inline const std::vector<std::string> kCpuProviders_ = {"CPUExecutionProvider"};
};

TEST(OnnxExecutionProviderListCalculator, KeepsAvailableProvidersInPreferenceOrder) {
  const OnnxExecutionProviderList list = OnnxExecutionProviderListCalculator::Run(
      {"coreml", "cpu"}, OnnxExecutionProviderListCalculatorTest::kMacProviders_);
  EXPECT_EQ(list.resolved(), (std::vector<std::string>{"coreml", "cpu"}));
  EXPECT_TRUE(list.skipped().empty());
}

TEST(OnnxExecutionProviderListCalculator, SkipsProvidersTheRuntimeLacksAndEndsWithCpu) {
  const OnnxExecutionProviderList list = OnnxExecutionProviderListCalculator::Run(
      {"coreml", "DirectML"}, OnnxExecutionProviderListCalculatorTest::kCpuProviders_);
  EXPECT_EQ(list.resolved(), (std::vector<std::string>{"cpu"}));
  EXPECT_EQ(list.skipped(), (std::vector<std::string>{"coreml: not in this ONNX Runtime build",
                                                      "dml: not in this ONNX Runtime build"}));
}

TEST(OnnxExecutionProviderListCalculator, SkipsUnknownDuplicateAndAfterCpuEntries) {
  const OnnxExecutionProviderList list = OnnxExecutionProviderListCalculator::Run(
      {"CoreML", "metal", "coreml", "cpu", "dml"},
      OnnxExecutionProviderListCalculatorTest::kMacProviders_);
  EXPECT_EQ(list.resolved(), (std::vector<std::string>{"coreml", "cpu"}));
  EXPECT_EQ(list.skipped(),
            (std::vector<std::string>{"metal: unknown execution provider", "coreml: listed twice",
                                      "dml: listed after cpu"}));
}

TEST(OnnxExecutionProviderListCalculator, EmptyRequestMeansThePlatformDefault) {
  const std::vector<std::string> platform_default =
      OnnxExecutionProviderListCalculator::PlatformDefault();
  ASSERT_FALSE(platform_default.empty());
  EXPECT_EQ(platform_default.back(), "cpu");
#if defined(__APPLE__)
  EXPECT_EQ(platform_default, (std::vector<std::string>{"coreml", "cpu"}));
  EXPECT_EQ(OnnxExecutionProviderListCalculator::Run(
                {}, OnnxExecutionProviderListCalculatorTest::kMacProviders_)
                .resolved(),
            (std::vector<std::string>{"coreml", "cpu"}));
#elif defined(PHASE_HAS_DML_EXECUTION_PROVIDER)
  EXPECT_EQ(platform_default, (std::vector<std::string>{"dml", "cpu"}));
  EXPECT_EQ(OnnxExecutionProviderListCalculator::Run(
                {}, OnnxExecutionProviderListCalculatorTest::kCpuProviders_)
                .resolved(),
            (std::vector<std::string>{"cpu"}));
#else
  EXPECT_EQ(platform_default, (std::vector<std::string>{"cpu"}));
  EXPECT_EQ(OnnxExecutionProviderListCalculator::Run(
                {}, OnnxExecutionProviderListCalculatorTest::kCpuProviders_)
                .resolved(),
            (std::vector<std::string>{"cpu"}));
#endif
}

TEST(OnnxExecutionProviderListCalculator, MapsEngineAndRuntimeNames) {
  EXPECT_EQ(OnnxExecutionProviderListCalculator::RuntimeName("coreml"), "CoreMLExecutionProvider");
  EXPECT_EQ(OnnxExecutionProviderListCalculator::RuntimeName("dml"), "DmlExecutionProvider");
  EXPECT_EQ(OnnxExecutionProviderListCalculator::RuntimeName("metal"), "");
  EXPECT_EQ(OnnxExecutionProviderListCalculator::EngineName("DmlExecutionProvider"), "dml");
  EXPECT_EQ(OnnxExecutionProviderListCalculator::RuntimeName("cuda"), "");
  EXPECT_EQ(OnnxExecutionProviderListCalculator::EngineName("XnnpackExecutionProvider"), "");
}

}  // namespace phase::infrastructure::onnx
