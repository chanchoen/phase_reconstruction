#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_ENTITY_GPU_TYPES_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_ENTITY_GPU_TYPES_H_

#include <cstdint>

namespace phase::infrastructure::splat {

struct GpuSplatEntity {
  float turn_w = 1.0f;
  float turn_x = 0.0f;
  float turn_y = 0.0f;
  float turn_z = 0.0f;
  float shift_x = 0.0f;
  float shift_y = 0.0f;
  float shift_z = 0.0f;
  std::uint32_t flags = 0u;

  static constexpr std::uint32_t kHidden_ = 1u;
  static constexpr std::uint32_t kMoved_ = 2u;
  static constexpr std::uint32_t kOpacityShift_ = 8u;
  static constexpr std::uint32_t kOpacityMask_ = 255u;

  bool is_hidden() const { return (flags & kHidden_) != 0u; }
  bool is_moved() const { return (flags & kMoved_) != 0u; }
  bool operator==(const GpuSplatEntity& other) const {
    return turn_w == other.turn_w && turn_x == other.turn_x && turn_y == other.turn_y &&
           turn_z == other.turn_z && shift_x == other.shift_x && shift_y == other.shift_y &&
           shift_z == other.shift_z && flags == other.flags;
  }
  bool operator!=(const GpuSplatEntity& other) const { return !(*this == other); }
};
static_assert(sizeof(GpuSplatEntity) == 8 * 4, "GpuSplatEntity must match the GLSL struct layout.");

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_ENTITY_GPU_TYPES_H_
