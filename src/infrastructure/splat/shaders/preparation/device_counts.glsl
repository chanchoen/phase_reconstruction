#ifndef SPLAT_PREPARATION_DEVICE_COUNTS_GLSL_
#define SPLAT_PREPARATION_DEVICE_COUNTS_GLSL_

const uint kVisibleCountSlot = 0u;
const uint kEntryCountSlot = 1u;

#ifdef DEVICE_COUNT_BINDING
layout(std430, set = 0, binding = DEVICE_COUNT_BINDING) readonly buffer DeviceCountBuffer {
  uint device_counts[];
};

uint ResolveCount(uint capacity, uint slot) {
  return min(capacity, device_counts[slot]);
}

bool IsEntryOverflow(uint entry_capacity) {
  return device_counts[kEntryCountSlot] > entry_capacity;
}
#endif

#endif
