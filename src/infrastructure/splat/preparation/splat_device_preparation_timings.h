#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_DEVICE_PREPARATION_TIMINGS_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_DEVICE_PREPARATION_TIMINGS_H_

#include <cstdint>

namespace phase::infrastructure::splat {

class SplatDevicePreparationTimings {
 public:
  double projection_milliseconds() const;
  void set_projection_milliseconds(double projection_milliseconds);
  double sort_milliseconds() const;
  void set_sort_milliseconds(double sort_milliseconds);
  int visible_splat_count() const;
  void set_visible_splat_count(int visible_splat_count);
  std::int64_t tile_entry_count() const;
  void set_tile_entry_count(std::int64_t tile_entry_count);

 private:
  double projection_milliseconds_ = 0.0;
  double sort_milliseconds_ = 0.0;
  int visible_splat_count_ = 0;
  std::int64_t tile_entry_count_ = 0;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_DEVICE_PREPARATION_TIMINGS_H_
