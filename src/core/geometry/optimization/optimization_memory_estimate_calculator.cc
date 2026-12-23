#include "core/geometry/optimization/optimization_memory_estimate_calculator.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace phase::core::geometry {

std::size_t OptimizationMemoryEstimate::gaussian_count() const {
  return gaussian_count_;
}

void OptimizationMemoryEstimate::set_gaussian_count(std::size_t gaussian_count) {
  gaussian_count_ = gaussian_count;
}

std::size_t OptimizationMemoryEstimate::view_bytes() const {
  return view_bytes_;
}

void OptimizationMemoryEstimate::set_view_bytes(std::size_t view_bytes) {
  view_bytes_ = view_bytes;
}

std::size_t OptimizationMemoryEstimate::host_bytes_per_gaussian() const {
  return host_bytes_per_gaussian_;
}

void OptimizationMemoryEstimate::set_host_bytes_per_gaussian(std::size_t host_bytes_per_gaussian) {
  host_bytes_per_gaussian_ = host_bytes_per_gaussian;
}

std::size_t OptimizationMemoryEstimate::device_bytes_per_gaussian() const {
  return device_bytes_per_gaussian_;
}

void OptimizationMemoryEstimate::set_device_bytes_per_gaussian(
    std::size_t device_bytes_per_gaussian) {
  device_bytes_per_gaussian_ = device_bytes_per_gaussian;
}

std::size_t OptimizationMemoryEstimate::tile_entry_bytes_per_gaussian() const {
  return tile_entry_bytes_per_gaussian_;
}

void OptimizationMemoryEstimate::set_tile_entry_bytes_per_gaussian(
    std::size_t tile_entry_bytes_per_gaussian) {
  tile_entry_bytes_per_gaussian_ = tile_entry_bytes_per_gaussian;
}

std::size_t OptimizationMemoryEstimate::tile_entry_bytes_bound() const {
  return tile_entry_bytes_bound_;
}

void OptimizationMemoryEstimate::set_tile_entry_bytes_bound(std::size_t tile_entry_bytes_bound) {
  tile_entry_bytes_bound_ = tile_entry_bytes_bound;
}

std::size_t OptimizationMemoryEstimate::host_render_bytes() const {
  return host_render_bytes_;
}

void OptimizationMemoryEstimate::set_host_render_bytes(std::size_t host_render_bytes) {
  host_render_bytes_ = host_render_bytes;
}

std::size_t OptimizationMemoryEstimate::device_render_bytes() const {
  return device_render_bytes_;
}

void OptimizationMemoryEstimate::set_device_render_bytes(std::size_t device_render_bytes) {
  device_render_bytes_ = device_render_bytes;
}

std::size_t OptimizationMemoryBackend::tile_entry_bytes_bound() const {
  return tile_entry_bytes_bound_;
}

void OptimizationMemoryBackend::set_tile_entry_bytes_bound(std::size_t tile_entry_bytes_bound) {
  tile_entry_bytes_bound_ = tile_entry_bytes_bound;
}

double OptimizationMemoryBackend::tile_entries_per_gaussian() const {
  return tile_entries_per_gaussian_;
}

void OptimizationMemoryBackend::set_tile_entries_per_gaussian(double tile_entries_per_gaussian) {
  tile_entries_per_gaussian_ = tile_entries_per_gaussian;
}

std::size_t OptimizationMemoryEstimate::RequiredBytes(bool covers_host_memory) const {
  return RequiredBytesAt(gaussian_count_, covers_host_memory);
}

std::size_t OptimizationMemoryEstimate::RequiredBytesAt(std::size_t count,
                                                        bool covers_host_memory) const {
  const std::size_t tile_entry_bytes = tile_entry_bytes_bound_ > 0
                                           ? tile_entry_bytes_bound_
                                           : count * tile_entry_bytes_per_gaussian_;
  const std::size_t device =
      device_render_bytes_ + count * device_bytes_per_gaussian_ + tile_entry_bytes;
  if (!covers_host_memory) {
    return device;
  }
  return device + view_bytes_ + host_render_bytes_ + count * host_bytes_per_gaussian_;
}

std::size_t OptimizationMemoryEstimate::LargestGaussianCountWithin(std::size_t budget_bytes,
                                                                   bool covers_host_memory) const {
  const std::size_t fixed = RequiredBytesAt(0, covers_host_memory);
  const std::size_t per_gaussian =
      device_bytes_per_gaussian_ + (covers_host_memory ? host_bytes_per_gaussian_ : 0);
  if (budget_bytes <= fixed || per_gaussian == 0) {
    return 0;
  }
  std::size_t fitting = 0;
  std::size_t over = (budget_bytes - fixed) / per_gaussian + 1;
  while (over - fitting > 1) {
    const std::size_t middle = fitting + (over - fitting) / 2;
    if (RequiredBytesAt(middle, covers_host_memory) <= budget_bytes) {
      fitting = middle;
    } else {
      over = middle;
    }
  }
  return fitting;
}

OptimizationMemoryEstimate OptimizationMemoryEstimateCalculator::Run(
    const domain::splat::GaussianSet& initial_gaussians,
    const std::vector<domain::frame::OptimizationView>& views,
    const domain::splat::OptimizationSettings& settings, const OptimizationMemoryBackend& backend,
    std::size_t view_cache_budget_bytes) {
  OptimizationMemoryEstimate estimate;
  const std::size_t initial_count = static_cast<std::size_t>(initial_gaussians.size());
  estimate.set_gaussian_count(std::max(
      initial_count, static_cast<std::size_t>(std::max(settings.max_gaussian_count(), 0))));

  std::size_t view_bytes = 0;
  std::size_t largest_pixel_count = 0;
  std::size_t cached_bytes = 0;
  for (const auto& view : views) {
    const domain::frame::ViewImage& image = view.image();
    if (image.codes() != nullptr) {
      view_bytes += image.codes()->pixels().size();
    } else if (image.source() != nullptr) {
      cached_bytes += static_cast<std::size_t>(image.width()) *
                      static_cast<std::size_t>(image.height()) *
                      domain::frame::RgbImage::kChannelCount_;
    }
    const domain::frame::PinholeCamera& camera = view.camera();
    largest_pixel_count =
        std::max(largest_pixel_count, static_cast<std::size_t>(camera.width()) *
                                          static_cast<std::size_t>(camera.height()));
  }
  view_bytes += std::min(cached_bytes, view_cache_budget_bytes);
  view_bytes += largest_pixel_count * kTargetBytesPerPixel_;
  estimate.set_view_bytes(view_bytes);

  const std::size_t parameters_per_gaussian =
      domain::splat::GaussianSet::kBaseParameterCount_ +
      static_cast<std::size_t>(initial_gaussians.sh_coefficients().cols());
  estimate.set_host_bytes_per_gaussian(parameters_per_gaussian * sizeof(float) * kHostCopies_ +
                                       kHostTransientBytesPerGaussian_);
  const std::size_t device_per_gaussian = kDeviceFrameBytesPerGaussian_;
  const double entries_per_gaussian = backend.tile_entries_per_gaussian() > 0.0
                                          ? backend.tile_entries_per_gaussian()
                                          : static_cast<double>(kTileEntriesPerGaussian_);
  const std::size_t bytes_per_entry =
      kDeviceBytesPerTileEntry_ + kDeviceCheckpointBytesPerTileEntry_;
  estimate.set_tile_entry_bytes_per_gaussian(static_cast<std::size_t>(std::ceil(
      entries_per_gaussian * static_cast<double>(bytes_per_entry) * kTileEntryHeadroom_)));
  estimate.set_tile_entry_bytes_bound(backend.tile_entry_bytes_bound());
  estimate.set_host_render_bytes(largest_pixel_count * kHostBytesPerPixel_);
  estimate.set_device_bytes_per_gaussian(
      device_per_gaussian + device_per_gaussian / kDeviceHeadroomDivisor_ +
      parameters_per_gaussian * sizeof(float) * kDeviceCopies_ + kDeviceChainBytesPerGaussian_ +
      kDeviceNoiseBytesPerGaussian_);
  estimate.set_device_render_bytes(largest_pixel_count * kDeviceBytesPerPixel_ +
                                   kContributionBandBytes_ +
                                   largest_pixel_count * kDeviceLossBytesPerPixel_);
  return estimate;
}

}  // namespace phase::core::geometry
