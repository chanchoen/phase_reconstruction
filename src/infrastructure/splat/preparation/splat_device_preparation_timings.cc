#include "infrastructure/splat/preparation/splat_device_preparation_timings.h"

namespace phase::infrastructure::splat {

double SplatDevicePreparationTimings::projection_milliseconds() const {
  return projection_milliseconds_;
}

void SplatDevicePreparationTimings::set_projection_milliseconds(double projection_milliseconds) {
  projection_milliseconds_ = projection_milliseconds;
}

double SplatDevicePreparationTimings::sort_milliseconds() const {
  return sort_milliseconds_;
}

void SplatDevicePreparationTimings::set_sort_milliseconds(double sort_milliseconds) {
  sort_milliseconds_ = sort_milliseconds;
}

int SplatDevicePreparationTimings::visible_splat_count() const {
  return visible_splat_count_;
}

void SplatDevicePreparationTimings::set_visible_splat_count(int visible_splat_count) {
  visible_splat_count_ = visible_splat_count;
}

std::int64_t SplatDevicePreparationTimings::tile_entry_count() const {
  return tile_entry_count_;
}

void SplatDevicePreparationTimings::set_tile_entry_count(std::int64_t tile_entry_count) {
  tile_entry_count_ = tile_entry_count;
}

}  // namespace phase::infrastructure::splat
