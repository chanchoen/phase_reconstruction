#ifndef BUNDLE_ADJUSTMENT_LINEARIZE_BUNDLE_ADJUSTMENT_GLSL_
#define BUNDLE_ADJUSTMENT_LINEARIZE_BUNDLE_ADJUSTMENT_GLSL_

#include "bundle_adjustment/bundle_adjustment_layout.glsl"

layout(local_size_x = 256, local_size_y = 1, local_size_z = 1) in;

const float kMinDepth = PHASE_SFM_MIN_DEPTH;
const float kSimplePinholeModel = float(PHASE_SFM_SIMPLE_PINHOLE_MODEL);
const float kPinholeModel = float(PHASE_SFM_PINHOLE_MODEL);

struct GpuBundleAdjustmentIntrinsics {
  float focal_x;
  float focal_y;
  float center_x;
  float center_y;
  float radial;
  float model;
  float second_radial;
  float first_tangential;
  float second_tangential;
  float reserved[3];
};

struct ProjectionJacobian {
  vec2 by_u;
  vec2 by_v;
  float by_shared[RESIDUAL_SIZE * SHARED_SIZE];
};

layout(std430, set = 0, binding = PHASE_SFM_LINEARIZATION_BINDING) writeonly buffer
    LinearizationBuffer {
  float linearization[];
};
layout(std430, set = 0, binding = PHASE_SFM_FIRST_STATE_BINDING + PHASE_SFM_POINT_STATE_SLOT)
    readonly buffer PointStateBuffer {
  float point_states[];
};
layout(std430, set = 0, binding = PHASE_SFM_FIRST_STATE_BINDING + PHASE_SFM_SHARED_STATE_SLOT)
    readonly buffer SharedStateBuffer {
  GpuBundleAdjustmentIntrinsics shared_states[];
};
layout(std430, set = 0, binding = PHASE_SFM_FIRST_STATE_BINDING + PHASE_SFM_ERROR_STATE_SLOT)
    readonly buffer ErrorBuffer {
  float errors[];
};

vec3 CalculatePointInCamera(uint camera, uint point) {
  const mat3 rotation = LoadRotation(camera);
  const vec3 translation =
      vec3(camera_states[camera].translation[0], camera_states[camera].translation[1],
           camera_states[camera].translation[2]);
  const uint point_base = point * 3u;
  const vec3 position =
      vec3(point_states[point_base], point_states[point_base + 1u], point_states[point_base + 2u]);
  return rotation * position + translation;
}

void ClearLinearization(uint base) {
  for (uint index = 0u; index < kLinearizationSize; ++index) {
    linearization[base + index] = 0.0;
  }
}

ProjectionJacobian CalculateProjectionJacobian(float u, float v,
                                               GpuBundleAdjustmentIntrinsics intrinsics) {
  const float focal_x = intrinsics.focal_x;
  const float focal_y = intrinsics.focal_y;
  const float radial = intrinsics.radial;
  const float squared_radius = u * u + v * v;
  ProjectionJacobian jacobian;
#ifdef TANGENTIAL_DISTORTION
  const float second_radial = intrinsics.second_radial;
  const vec2 tangential = vec2(intrinsics.first_tangential, intrinsics.second_tangential);
  const float radial_slope = radial + 2.0 * second_radial * squared_radius;
  const float distortion =
      1.0 + radial * squared_radius + second_radial * squared_radius * squared_radius;
  const float cross_slope =
      2.0 * u * v * radial_slope + 2.0 * tangential.x * u + 2.0 * tangential.y * v;
  jacobian.by_u = vec2(focal_x * (distortion + 2.0 * u * u * radial_slope +
                                  2.0 * tangential.x * v + 6.0 * tangential.y * u),
                       focal_y * cross_slope);
  jacobian.by_v = vec2(focal_x * cross_slope,
                       focal_y * (distortion + 2.0 * v * v * radial_slope +
                                  6.0 * tangential.x * v + 2.0 * tangential.y * u));
  jacobian.by_shared[0] = u * distortion + 2.0 * tangential.x * u * v +
                          tangential.y * (squared_radius + 2.0 * u * u);
  jacobian.by_shared[1] = 0.0;
  jacobian.by_shared[2] = focal_x * u * squared_radius;
  jacobian.by_shared[3] = focal_x * u * squared_radius * squared_radius;
  jacobian.by_shared[4] = focal_x * 2.0 * u * v;
  jacobian.by_shared[5] = focal_x * (squared_radius + 2.0 * u * u);
  jacobian.by_shared[6] = 0.0;
  jacobian.by_shared[7] = v * distortion + tangential.x * (squared_radius + 2.0 * v * v) +
                          2.0 * tangential.y * u * v;
  jacobian.by_shared[8] = focal_y * v * squared_radius;
  jacobian.by_shared[9] = focal_y * v * squared_radius * squared_radius;
  jacobian.by_shared[10] = focal_y * (squared_radius + 2.0 * v * v);
  jacobian.by_shared[11] = focal_y * 2.0 * u * v;
#else
  const float model = intrinsics.model;
  const float distortion = 1.0 + radial * squared_radius;
  jacobian.by_u = vec2(focal_x * (distortion + 2.0 * radial * u * u),
                       focal_y * 2.0 * radial * u * v);
  jacobian.by_v = vec2(focal_x * 2.0 * radial * u * v,
                       focal_y * (distortion + 2.0 * radial * v * v));
  jacobian.by_shared[0] = u;
  jacobian.by_shared[1] = 0.0;
  jacobian.by_shared[2] = v;
  jacobian.by_shared[3] = 0.0;
  if (model == kPinholeModel) {
    jacobian.by_shared[2] = 0.0;
    jacobian.by_shared[3] = v;
  } else if (model != kSimplePinholeModel) {
    jacobian.by_shared[0] = distortion * u;
    jacobian.by_shared[1] = squared_radius * focal_x * u;
    jacobian.by_shared[2] = distortion * v;
    jacobian.by_shared[3] = squared_radius * focal_y * v;
  }
#endif
  return jacobian;
}

void WriteLinearization(uint base, float weight, vec2 error, vec3 in_camera, float u, float v,
                        float inverse_depth, ProjectionJacobian jacobian) {
  vec3 by_point[2];
  by_point[0] = weight * vec3(jacobian.by_u.x * inverse_depth, jacobian.by_v.x * inverse_depth,
                              -(jacobian.by_u.x * u + jacobian.by_v.x * v) * inverse_depth);
  by_point[1] = weight * vec3(jacobian.by_u.y * inverse_depth, jacobian.by_v.y * inverse_depth,
                              -(jacobian.by_u.y * u + jacobian.by_v.y * v) * inverse_depth);
  for (uint row = 0u; row < RESIDUAL_SIZE; ++row) {
    linearization[base + row] = weight * error[row];
    linearization[base + kPointJacobianOffset + row * 3u] = by_point[row].x;
    linearization[base + kPointJacobianOffset + row * 3u + 1u] = by_point[row].y;
    linearization[base + kPointJacobianOffset + row * 3u + 2u] = by_point[row].z;
  }
  for (uint index = 0u; index < RESIDUAL_SIZE * SHARED_SIZE; ++index) {
    linearization[base + kSharedJacobianOffset + index] = weight * jacobian.by_shared[index];
  }
  linearization[base + kCameraPointOffset] = in_camera.x;
  linearization[base + kCameraPointOffset + 1u] = in_camera.y;
  linearization[base + kCameraPointOffset + 2u] = in_camera.z;
}

void main() {
  const uint observation = gl_GlobalInvocationID.x;
  if (observation >= constants.item_count) {
    return;
  }
  const uint base = observation * kLinearizationSize;
  const uint camera = observation_cameras[observation];
  const vec3 in_camera = CalculatePointInCamera(camera, observation_points[observation]);
  if (!(in_camera.z > kMinDepth)) {
    ClearLinearization(base);
    return;
  }
  const float inverse_depth = 1.0 / in_camera.z;
  const float u = in_camera.x * inverse_depth;
  const float v = in_camera.y * inverse_depth;
  const vec2 error =
      vec2(errors[observation * RESIDUAL_SIZE], errors[observation * RESIDUAL_SIZE + 1u]);
  const float weight = sqrt(CalculateHuberWeight(length(error)));
  const ProjectionJacobian jacobian =
      CalculateProjectionJacobian(u, v, shared_states[camera_shared[camera]]);
  WriteLinearization(base, weight, error, in_camera, u, v, inverse_depth, jacobian);
}

#endif
