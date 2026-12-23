#include "apps/library/structure_from_motion_composer.h"

#include <gtest/gtest.h>

#include <memory>

#include "test_support/fake_sparse_mapper.h"

namespace phase::apps::library {

TEST(StructureFromMotionComposerTest, ComposesEveryPortWithoutOpeningADevice) {
  const StructureFromMotionPorts ports = StructureFromMotionComposer::Run();
  EXPECT_NE(ports.feature_extractor(), nullptr);
  EXPECT_NE(ports.feature_matcher(), nullptr);
  EXPECT_NE(ports.sparse_mapper(), nullptr);
}

TEST(StructureFromMotionComposerTest, PortsKeepWhatIsSet) {
  const std::shared_ptr<core::ports::SparseMapper> mapper =
      std::make_shared<phase::test_support::FakeSparseMapper>();
  StructureFromMotionPorts ports;
  EXPECT_EQ(ports.sparse_mapper(), nullptr);
  ports.set_sparse_mapper(mapper);
  EXPECT_EQ(ports.sparse_mapper(), mapper);
  EXPECT_EQ(ports.feature_extractor(), nullptr);
  EXPECT_EQ(ports.feature_matcher(), nullptr);
}

}  // namespace phase::apps::library
