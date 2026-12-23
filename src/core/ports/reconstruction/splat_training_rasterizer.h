#ifndef CORE_PORTS_RECONSTRUCTION_SPLAT_TRAINING_RASTERIZER_H_
#define CORE_PORTS_RECONSTRUCTION_SPLAT_TRAINING_RASTERIZER_H_

#include <cstddef>
#include <memory>
#include <optional>

#include "core/ports/reconstruction/gaussian_parameter_updater.h"
#include "core/ports/reconstruction/photometric_loss_calculator.h"
#include "core/ports/reconstruction/splat_rasterizer.h"
#include "core/ports/reconstruction/splat_rasterizer_cache.h"
#include "domain/frame/loss_weight_plane.h"
#include "domain/frame/photometric_loss.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rgb_image.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/gaussian_set_gradients.h"
#include "domain/splat/rasterizer_memory_budget.h"
#include "domain/splat/render_settings.h"

namespace phase::core::ports {
class SplatRasterizerWorkload {
 public:
  std::size_t tile_entry_count() const;
  void set_tile_entry_count(std::size_t tile_entry_count);
  std::size_t gaussian_count() const;
  void set_gaussian_count(std::size_t gaussian_count);
  int band_count() const;
  void set_band_count(int band_count);
  double max_tile_entries_per_gaussian() const;
  void set_max_tile_entries_per_gaussian(double max_tile_entries_per_gaussian);
  std::size_t device_allocated_bytes() const;
  void set_device_allocated_bytes(std::size_t device_allocated_bytes);
  std::size_t device_peak_allocated_bytes() const;
  void set_device_peak_allocated_bytes(std::size_t device_peak_allocated_bytes);

 private:
  std::size_t tile_entry_count_ = 0;
  std::size_t gaussian_count_ = 0;
  int band_count_ = 0;
  double max_tile_entries_per_gaussian_ = 0.0;
  std::size_t device_allocated_bytes_ = 0;
  std::size_t device_peak_allocated_bytes_ = 0;
};

class SplatRasterizerLossAndBackwardResult {
 public:
  const domain::frame::PhotometricLoss& loss() const;
  domain::frame::PhotometricLoss& loss();
  void set_loss(const domain::frame::PhotometricLoss& loss);
  const domain::splat::GaussianSetGradients& gradients() const;
  domain::splat::GaussianSetGradients& gradients();
  void set_gradients(const domain::splat::GaussianSetGradients& gradients);

 private:
  domain::frame::PhotometricLoss loss_;
  domain::splat::GaussianSetGradients gradients_;
};

class SplatTrainingRasterizer : public SplatRasterizer {
 public:
  virtual domain::splat::SplatRasterizerMemoryBudget memory_budget() const = 0;
  virtual SplatRasterizerWorkload last_workload() const = 0;
  virtual void ReleaseCachedMemory() = 0;

  virtual std::unique_ptr<PhotometricLossCalculator> CreatePhotometricLossCalculator() = 0;
  virtual std::unique_ptr<GaussianParameterUpdater> CreateGaussianParameterUpdater() = 0;
  virtual bool BindResidentParameters(GaussianParameterUpdater* updater) = 0;

  virtual std::optional<SplatRasterizerForwardResult> ForwardOnDevice(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings) = 0;

  virtual std::optional<SplatRasterizerLossAndBackwardResult> LossAndBackward(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings,
      std::shared_ptr<const SplatRasterizerCache> cache, const domain::frame::RgbImage& codes,
      const domain::frame::LossWeightPlane& loss_weight) = 0;

 protected:
  SplatTrainingRasterizer() = default;
  SplatTrainingRasterizer(const SplatTrainingRasterizer&) = default;
  SplatTrainingRasterizer& operator=(const SplatTrainingRasterizer&) = default;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_RECONSTRUCTION_SPLAT_TRAINING_RASTERIZER_H_
