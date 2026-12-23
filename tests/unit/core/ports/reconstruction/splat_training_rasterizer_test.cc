#include "core/ports/reconstruction/splat_training_rasterizer.h"

#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace phase::core::ports {

class EchoCache final : public SplatRasterizerCache {
 public:
  explicit EchoCache(int value) : value_(value) {}

  int value() const { return value_; }

 private:
  int value_;
};

class EchoRasterizer final : public SplatTrainingRasterizer {
 public:
  domain::splat::SplatRasterizerMemoryBudget memory_budget() const override { return {}; }
  core::ports::SplatRasterizerWorkload last_workload() const override { return {}; }
  void ReleaseCachedMemory() override {}
  bool BindResidentParameters(core::ports::GaussianParameterUpdater*) override { return false; }
  std::optional<core::ports::SplatRasterizerForwardResult> ForwardOnDevice(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings) override {
    return Forward(gaussians, camera, settings);
  }
  std::optional<core::ports::SplatRasterizerForwardResult> ForwardGiven(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings) override {
    return Forward(gaussians, camera, settings);
  }
  std::string backend_name() const override { return "echo"; }

  std::optional<SplatRasterizerForwardResult> Forward(
      const domain::splat::GaussianSet&, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings&) override {
    SplatRasterizerForwardResult result;
    result.image().set_red(Eigen::MatrixXf::Constant(camera.height(), camera.width(), 0.5f));
    result.set_cache(std::make_shared<EchoCache>(++forward_count_));
    return result;
  }

  std::unique_ptr<PhotometricLossCalculator> CreatePhotometricLossCalculator() override {
    return nullptr;
  }

  std::unique_ptr<GaussianParameterUpdater> CreateGaussianParameterUpdater() override {
    return nullptr;
  }

  std::optional<SplatRasterizerLossAndBackwardResult> LossAndBackward(
      const domain::splat::GaussianSet&, const domain::frame::PinholeCamera&,
      const domain::splat::RenderSettings&, std::shared_ptr<const SplatRasterizerCache> cache,
      const domain::frame::RgbImage&, const domain::frame::LossWeightPlane&) override {
    SplatRasterizerLossAndBackwardResult result;
    const EchoCache* echo = dynamic_cast<const EchoCache*>(cache.get());
    result.gradients().set_positions(
        Eigen::MatrixXf::Constant(1, 3, echo == nullptr ? -1.0f : echo->value()));
    return result;
  }

 private:
  int forward_count_ = 0;
};

static float LossStepEcho(SplatTrainingRasterizer& rasterizer,
                          std::shared_ptr<const SplatRasterizerCache> cache) {
  return rasterizer
      .LossAndBackward(domain::splat::GaussianSet(), domain::frame::PinholeCamera(),
                       domain::splat::RenderSettings(), std::move(cache), domain::frame::RgbImage(),
                       domain::frame::LossWeightPlane())
      ->gradients()
      .positions()(0, 0);
}

TEST(SplatTrainingRasterizer, CacheTravelsOpaquelyFromForwardToTheLossStep) {
  const std::shared_ptr<SplatTrainingRasterizer> rasterizer = std::make_shared<EchoRasterizer>();
  EXPECT_EQ(rasterizer->backend_name(), "echo");
  domain::frame::PinholeCamera camera;
  camera.set_width(4);
  camera.set_height(3);
  const domain::splat::GaussianSet gaussians;
  const domain::splat::RenderSettings settings;
  SplatRasterizerForwardResult first = *rasterizer->Forward(gaussians, camera, settings);
  SplatRasterizerForwardResult second = *rasterizer->Forward(gaussians, camera, settings);
  EXPECT_EQ(first.image().red().rows(), 3);
  EXPECT_EQ(LossStepEcho(*rasterizer, second.cache()), 2.0f);
  EXPECT_EQ(LossStepEcho(*rasterizer, first.cache()), 1.0f);
  EXPECT_EQ(LossStepEcho(*rasterizer, nullptr), -1.0f);
  EXPECT_EQ(SplatRasterizerForwardResult{}.cache(), nullptr);
}

TEST(SplatTrainingRasterizer, ForwardOnDeviceIsTheRenderPortForwardUnlessOverridden) {
  const std::shared_ptr<SplatTrainingRasterizer> rasterizer = std::make_shared<EchoRasterizer>();
  domain::frame::PinholeCamera camera;
  camera.set_width(4);
  camera.set_height(3);
  const domain::splat::GaussianSet gaussians;
  const domain::splat::RenderSettings settings;
  const std::optional<SplatRasterizerForwardResult> forward =
      rasterizer->ForwardOnDevice(gaussians, camera, settings);
  ASSERT_TRUE(forward.has_value());
  EXPECT_EQ(forward->image().red().cols(), 4);
  EXPECT_EQ(LossStepEcho(*rasterizer, forward->cache()), 1.0f);
  EXPECT_FALSE(rasterizer->BindResidentParameters(nullptr));
}

TEST(SplatRasterizerWorkloadTest, StartsWithNoWork) {
  const SplatRasterizerWorkload workload;
  EXPECT_EQ(workload.tile_entry_count(), 0u);
  EXPECT_EQ(workload.gaussian_count(), 0u);
  EXPECT_EQ(workload.band_count(), 0);
  EXPECT_EQ(workload.max_tile_entries_per_gaussian(), 0.0);
  EXPECT_EQ(workload.device_allocated_bytes(), 0u);
  EXPECT_EQ(workload.device_peak_allocated_bytes(), 0u);
}

TEST(SplatRasterizerWorkloadTest, KeepsTheFieldsItIsGiven) {
  SplatRasterizerWorkload workload;
  workload.set_tile_entry_count(100);
  workload.set_gaussian_count(20);
  workload.set_band_count(3);
  workload.set_max_tile_entries_per_gaussian(12.5);
  workload.set_device_allocated_bytes(4096);
  workload.set_device_peak_allocated_bytes(8192);
  EXPECT_EQ(workload.tile_entry_count(), 100u);
  EXPECT_EQ(workload.gaussian_count(), 20u);
  EXPECT_EQ(workload.band_count(), 3);
  EXPECT_EQ(workload.max_tile_entries_per_gaussian(), 12.5);
  EXPECT_EQ(workload.device_allocated_bytes(), 4096u);
  EXPECT_EQ(workload.device_peak_allocated_bytes(), 8192u);
}

TEST(SplatRasterizerWorkloadTest, IsTheEmptyWorkloadUnlessARasterizerReportsOne) {
  const std::shared_ptr<SplatTrainingRasterizer> rasterizer = std::make_shared<EchoRasterizer>();
  EXPECT_EQ(rasterizer->last_workload().gaussian_count(), 0u);
}

TEST(SplatRasterizerLossAndBackwardResultTest, StartsWithAZeroLossAndNoGradients) {
  const SplatRasterizerLossAndBackwardResult result;
  EXPECT_EQ(result.loss().value(), 0.0);
  EXPECT_EQ(result.gradients().positions().size(), 0);
}

TEST(SplatRasterizerLossAndBackwardResultTest, KeepsTheFieldsItIsGiven) {
  domain::frame::PhotometricLoss loss;
  loss.set_value(0.25);
  domain::splat::GaussianSetGradients gradients;
  gradients.set_positions(Eigen::MatrixXf::Constant(2, 3, 1.0f));
  SplatRasterizerLossAndBackwardResult result;
  result.set_loss(loss);
  result.set_gradients(gradients);
  EXPECT_EQ(result.loss().value(), 0.25);
  EXPECT_EQ(result.gradients().positions().rows(), 2);
}

TEST(SplatRasterizerLossAndBackwardResultTest, ChangesInPlaceThroughTheEditAccessors) {
  SplatRasterizerLossAndBackwardResult result;
  result.loss().set_value(0.5);
  result.gradients().positions() = Eigen::MatrixXf::Constant(4, 3, 2.0f);
  EXPECT_EQ(result.loss().value(), 0.5);
  EXPECT_EQ(result.gradients().positions().rows(), 4);
}

}  // namespace phase::core::ports
