#ifndef CORE_GEOMETRY_OPTIMIZATION_OPTIMIZATION_MEMORY_ESTIMATE_CALCULATOR_H_
#define CORE_GEOMETRY_OPTIMIZATION_OPTIMIZATION_MEMORY_ESTIMATE_CALCULATOR_H_

#include <cstddef>
#include <vector>

#include "domain/frame/optimization_view.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/optimization_settings.h"

namespace phase::core::geometry {

class OptimizationMemoryEstimate {
 public:
  std::size_t RequiredBytes(bool covers_host_memory) const;
  std::size_t RequiredBytesAt(std::size_t count, bool covers_host_memory) const;
  std::size_t LargestGaussianCountWithin(std::size_t budget_bytes, bool covers_host_memory) const;

  std::size_t gaussian_count() const;
  void set_gaussian_count(std::size_t gaussian_count);
  std::size_t view_bytes() const;
  void set_view_bytes(std::size_t view_bytes);
  std::size_t host_bytes_per_gaussian() const;
  void set_host_bytes_per_gaussian(std::size_t host_bytes_per_gaussian);
  std::size_t device_bytes_per_gaussian() const;
  void set_device_bytes_per_gaussian(std::size_t device_bytes_per_gaussian);
  std::size_t tile_entry_bytes_per_gaussian() const;
  void set_tile_entry_bytes_per_gaussian(std::size_t tile_entry_bytes_per_gaussian);
  std::size_t tile_entry_bytes_bound() const;
  void set_tile_entry_bytes_bound(std::size_t tile_entry_bytes_bound);
  std::size_t host_render_bytes() const;
  void set_host_render_bytes(std::size_t host_render_bytes);
  std::size_t device_render_bytes() const;
  void set_device_render_bytes(std::size_t device_render_bytes);

 private:
  std::size_t gaussian_count_ = 0;
  std::size_t view_bytes_ = 0;
  std::size_t host_bytes_per_gaussian_ = 0;
  std::size_t device_bytes_per_gaussian_ = 0;
  std::size_t tile_entry_bytes_per_gaussian_ = 0;
  std::size_t tile_entry_bytes_bound_ = 0;
  std::size_t host_render_bytes_ = 0;
  std::size_t device_render_bytes_ = 0;
};

class OptimizationMemoryBackend {
 public:
  std::size_t tile_entry_bytes_bound() const;
  void set_tile_entry_bytes_bound(std::size_t tile_entry_bytes_bound);
  double tile_entries_per_gaussian() const;
  void set_tile_entries_per_gaussian(double tile_entries_per_gaussian);

 private:
  std::size_t tile_entry_bytes_bound_ = 0;
  double tile_entries_per_gaussian_ = 0.0;
};

class OptimizationMemoryEstimateCalculator {
 public:
  static OptimizationMemoryEstimate Run(const domain::splat::GaussianSet& initial_gaussians,
                                        const std::vector<domain::frame::OptimizationView>& views,
                                        const domain::splat::OptimizationSettings& settings,
                                        const OptimizationMemoryBackend& backend = {},
                                        std::size_t view_cache_budget_bytes = 0);

  static constexpr std::size_t kTileEntriesPerGaussian_ = 8;
  static constexpr std::size_t kHostTransientBytesPerGaussian_ = 512;
  static constexpr std::size_t kHostBytesPerPixel_ = 256;
  static constexpr std::size_t kDeviceBytesPerPixel_ = 40;
  static constexpr std::size_t kContributionBandBytes_ = std::size_t{256} << 20;
  static constexpr std::size_t kTargetBytesPerPixel_ = 3 * sizeof(float);
  static constexpr std::size_t kHostCopies_ = 4;
  static constexpr std::size_t kDeviceCopies_ = 4;
  static constexpr std::size_t kDeviceChainBytesPerGaussian_ = 16;
  static constexpr std::size_t kDeviceNoiseBytesPerGaussian_ = 24;
  static constexpr std::size_t kDeviceBytesPerTileEntry_ = 2 * 2 * 4 + 36;
  static constexpr std::size_t kDeviceCheckpointBytesPerTileEntry_ = 32;
  static constexpr std::size_t kDeviceLossBytesPerPixel_ = 36 * sizeof(float);

 private:
  static constexpr std::size_t kDeviceHeadroomDivisor_ = 4;
  static constexpr double kTileEntryHeadroom_ = 1.25;
  static constexpr std::size_t kDeviceFrameBytesPerGaussian_ = 68 * 2 + 36;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_OPTIMIZATION_OPTIMIZATION_MEMORY_ESTIMATE_CALCULATOR_H_
