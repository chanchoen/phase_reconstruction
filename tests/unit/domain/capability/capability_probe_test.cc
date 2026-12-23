#include "domain/capability/capability_probe.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace phase::domain::capability {

TEST(CapabilityProbeTest, StartsAsAnEmptyAvailableProbe) {
  CapabilityProbe probe;
  EXPECT_TRUE(probe.id().empty());
  EXPECT_EQ(probe.state(), CapabilityState::kAvailable);
  EXPECT_TRUE(probe.location().empty());
  EXPECT_TRUE(probe.missing().empty());
  EXPECT_TRUE(probe.version().empty());
  EXPECT_TRUE(probe.reason_code().empty());
  EXPECT_TRUE(probe.detail().empty());
}

TEST(CapabilityProbeTest, KeepsTheFieldsItIsGiven) {
  CapabilityProbe probe;
  probe.set_id(CapabilityProbe::kSam3_);
  probe.set_state(CapabilityState::kNeedsSetup);
  probe.set_location("models/sam3");
  probe.set_missing(std::vector<std::string>{"encoder.onnx"});
  probe.set_version("3.0");
  probe.set_reason_code("missing_files");
  probe.set_detail("encoder is missing");
  EXPECT_EQ(probe.id(), "sam3");
  EXPECT_EQ(probe.state(), CapabilityState::kNeedsSetup);
  EXPECT_EQ(probe.location(), "models/sam3");
  EXPECT_EQ(probe.missing(), std::vector<std::string>{"encoder.onnx"});
  EXPECT_EQ(probe.version(), "3.0");
  EXPECT_EQ(probe.reason_code(), "missing_files");
  EXPECT_EQ(probe.detail(), "encoder is missing");
}

TEST(CapabilityProbeTest, EditsTheMissingListInPlace) {
  CapabilityProbe probe;
  probe.missing().push_back("decoder.onnx");
  EXPECT_EQ(probe.missing(), std::vector<std::string>{"decoder.onnx"});
}

}  // namespace phase::domain::capability
