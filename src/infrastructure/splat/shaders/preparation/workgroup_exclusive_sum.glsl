#ifndef SPLAT_PREPARATION_WORKGROUP_EXCLUSIVE_SUM_GLSL_
#define SPLAT_PREPARATION_WORKGROUP_EXCLUSIVE_SUM_GLSL_

#include "preparation/preparation_types.glsl"

shared uint workgroup_scan[kThreadgroupSize];
shared uint workgroup_scan_subgroup_size;
shared uint workgroup_scan_is_subgroup_major;

uint WorkgroupScanPosition(out bool is_subgroup_major) {
  if (gl_LocalInvocationIndex == 0u) {
    workgroup_scan_subgroup_size = gl_SubgroupSize;
    workgroup_scan_is_subgroup_major = 1u;
  }
  barrier();
  if (gl_SubgroupSize != workgroup_scan_subgroup_size ||
      gl_NumSubgroups * gl_SubgroupSize != kThreadgroupSize) {
    atomicAnd(workgroup_scan_is_subgroup_major, 0u);
  }
  barrier();
  is_subgroup_major = workgroup_scan_is_subgroup_major != 0u;
  return is_subgroup_major ? gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID
                           : gl_LocalInvocationIndex;
}

uint WorkgroupExclusiveSum(uint value, uint position, bool is_subgroup_major, out uint total) {
  if (is_subgroup_major) {
    const uint inclusive = subgroupInclusiveAdd(value);
    if (gl_SubgroupInvocationID == gl_SubgroupSize - 1u) {
      workgroup_scan[gl_SubgroupID] = inclusive;
    }
    barrier();
    uint before = 0u;
    total = 0u;
    for (uint subgroup = 0u; subgroup < gl_NumSubgroups; ++subgroup) {
      const uint subgroup_total = workgroup_scan[subgroup];
      before += subgroup < gl_SubgroupID ? subgroup_total : 0u;
      total += subgroup_total;
    }
    barrier();
    return before + inclusive - value;
  }
  workgroup_scan[position] = value;
  barrier();
  for (uint offset = 1u; offset < kThreadgroupSize; offset <<= 1u) {
    const uint addend = position >= offset ? workgroup_scan[position - offset] : 0u;
    barrier();
    workgroup_scan[position] += addend;
    barrier();
  }
  const uint inclusive = workgroup_scan[position];
  total = workgroup_scan[kThreadgroupSize - 1u];
  barrier();
  return inclusive - value;
}

#endif
