#include "core/ports/reconstruction/splat_training_rasterizer.h"

namespace phase::core::ports {

std::size_t SplatRasterizerWorkload::tile_entry_count() const {
  return tile_entry_count_;
}

void SplatRasterizerWorkload::set_tile_entry_count(std::size_t tile_entry_count) {
  tile_entry_count_ = tile_entry_count;
}

std::size_t SplatRasterizerWorkload::gaussian_count() const {
  return gaussian_count_;
}

void SplatRasterizerWorkload::set_gaussian_count(std::size_t gaussian_count) {
  gaussian_count_ = gaussian_count;
}

int SplatRasterizerWorkload::band_count() const {
  return band_count_;
}

void SplatRasterizerWorkload::set_band_count(int band_count) {
  band_count_ = band_count;
}

double SplatRasterizerWorkload::max_tile_entries_per_gaussian() const {
  return max_tile_entries_per_gaussian_;
}

void SplatRasterizerWorkload::set_max_tile_entries_per_gaussian(
    double max_tile_entries_per_gaussian) {
  max_tile_entries_per_gaussian_ = max_tile_entries_per_gaussian;
}

std::size_t SplatRasterizerWorkload::device_allocated_bytes() const {
  return device_allocated_bytes_;
}

void SplatRasterizerWorkload::set_device_allocated_bytes(std::size_t device_allocated_bytes) {
  device_allocated_bytes_ = device_allocated_bytes;
}

std::size_t SplatRasterizerWorkload::device_peak_allocated_bytes() const {
  return device_peak_allocated_bytes_;
}

void SplatRasterizerWorkload::set_device_peak_allocated_bytes(
    std::size_t device_peak_allocated_bytes) {
  device_peak_allocated_bytes_ = device_peak_allocated_bytes;
}

const domain::frame::PhotometricLoss& SplatRasterizerLossAndBackwardResult::loss() const {
  return loss_;
}

domain::frame::PhotometricLoss& SplatRasterizerLossAndBackwardResult::loss() {
  return loss_;
}

void SplatRasterizerLossAndBackwardResult::set_loss(const domain::frame::PhotometricLoss& loss) {
  loss_ = loss;
}

const domain::splat::GaussianSetGradients& SplatRasterizerLossAndBackwardResult::gradients() const {
  return gradients_;
}

domain::splat::GaussianSetGradients& SplatRasterizerLossAndBackwardResult::gradients() {
  return gradients_;
}

void SplatRasterizerLossAndBackwardResult::set_gradients(
    const domain::splat::GaussianSetGradients& gradients) {
  gradients_ = gradients;
}

}  // namespace phase::core::ports
