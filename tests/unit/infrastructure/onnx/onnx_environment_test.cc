#include "infrastructure/onnx/onnx_environment.h"

#include <gtest/gtest.h>

#include "onnx_test_support.h"

namespace phase::infrastructure::onnx {

TEST(OnnxEnvironment, TwoOwnersShareTheRuntimeEnvironment) {
  OnnxEnvironment first({});
  OnnxEnvironment second({});
  ASSERT_NE(static_cast<OrtEnv*>(first.env()), nullptr);
  EXPECT_EQ(static_cast<OrtEnv*>(first.env()), static_cast<OrtEnv*>(second.env()));
}

TEST(OnnxEnvironment, KeepsTheLoggingLevelOfItsSettings) {
  OnnxEnvironmentSettings quiet_settings;
  quiet_settings.set_logging_level(OnnxLoggingLevel::kError);
  const OnnxEnvironment quiet(quiet_settings);
  EXPECT_EQ(quiet.logging_level(), OnnxLoggingLevel::kError);
  const OnnxEnvironment usual({});
  EXPECT_EQ(usual.logging_level(), OnnxLoggingLevel::kWarning);
}

TEST(OnnxEnvironment, ReportsThePinnedRuntimeVersion) {
  EXPECT_EQ(OnnxEnvironment::runtime_version(),
            test_support::OnnxTestModel::kPinnedRuntimeVersion_);
}

}  // namespace phase::infrastructure::onnx
