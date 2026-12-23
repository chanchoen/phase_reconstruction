#include "core/module/reconstruction/training/splat_rasterizer_memory_releaser.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

#include "wrapped_external/eigen_dense_include.h"

#include "core/ports/reconstruction/gaussian_parameter_updater.h"
#include "core/ports/reconstruction/splat_training_rasterizer.h"
#include "test_support/host_training_rasterizer.h"

namespace phase::core::module {

class ReleaseRecordingRasterizer final : public phase::test_support::HostTrainingRasterizer {
 public:
  explicit ReleaseRecordingRasterizer(bool throws_on_unbind)
      : throws_on_unbind_(throws_on_unbind) {}

  std::string backend_name() const override { return "release_recording"; }
  bool BindResidentParameters(ports::GaussianParameterUpdater* updater) override {
    if (updater == nullptr) {
      ++unbind_count;
    }
    if (throws_on_unbind_) {
      throw std::runtime_error("The device was lost.");
    }
    return false;
  }
  void ReleaseCachedMemory() override { ++release_count; }

  int unbind_count = 0;
  int release_count = 0;

 private:
  bool throws_on_unbind_;
};

TEST(SplatRasterizerMemoryReleaserTest, UnbindsAndReleasesWhenRun) {
  ReleaseRecordingRasterizer rasterizer(false);
  EXPECT_EQ(rasterizer.unbind_count, 0);
  EXPECT_EQ(rasterizer.release_count, 0);
  SplatRasterizerMemoryReleaser::Run(rasterizer);
  EXPECT_EQ(rasterizer.unbind_count, 1);
  EXPECT_EQ(rasterizer.release_count, 1);
}

TEST(SplatRasterizerMemoryReleaserTest, SwallowsFailuresWhileReleasing) {
  ReleaseRecordingRasterizer rasterizer(true);
  EXPECT_NO_THROW(SplatRasterizerMemoryReleaser::Run(rasterizer));
  EXPECT_EQ(rasterizer.unbind_count, 1);
  EXPECT_EQ(rasterizer.release_count, 0);
}

}  // namespace phase::core::module
