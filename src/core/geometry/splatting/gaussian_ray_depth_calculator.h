#ifndef CORE_GEOMETRY_SPLATTING_GAUSSIAN_RAY_DEPTH_CALCULATOR_H_
#define CORE_GEOMETRY_SPLATTING_GAUSSIAN_RAY_DEPTH_CALCULATOR_H_

#include <cstdint>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/splatting/gaussian_ray_index_generator.h"

namespace phase::core::geometry {

class GaussianRayDepthCalculator {
 public:
  static constexpr float kMaxAlpha_ = 0.99f;
  static constexpr float kMedianTransmittance_ = 0.5f;

  static Eigen::VectorXf Run(const GaussianRayIndex& index, const Eigen::Vector3f& origin,
                             const Eigen::MatrixXf& directions, float max_distance);

 private:
  static constexpr Eigen::Index kRaysPerTask_ = 256;
  static constexpr float kSpreadReach_ = 4.0f;
  static constexpr int kBisectionStepCount_ = 32;
  static constexpr float kInverseSquareRootTwo_ = 0.70710678f;

  struct RayHit {
    float distance = 0.0f;
    float alpha = 0.0f;
    float spread = 0.0f;
  };

  struct LevelWalk {
    float cell_size = 0.0f;
    std::size_t level = 0;
    Eigen::Vector3i cell = Eigen::Vector3i::Zero();
    Eigen::Vector3i step = Eigen::Vector3i::Zero();
    Eigen::Vector3f next_crossing = Eigen::Vector3f::Zero();
    Eigen::Vector3f crossing_step = Eigen::Vector3f::Zero();
    float entry = 0.0f;
  };

  struct Composite {
    float transmittance = 1.0f;
    bool is_done = false;
    std::vector<RayHit> taken;
  };

  static float CalculateReachableDistance(const GaussianRayIndex& index,
                                          const Eigen::Vector3f& origin, float max_distance);
  static float CalculateRayDepth(const GaussianRayIndex& index, const Eigen::Vector3f& origin,
                                 const Eigen::Vector3f& direction, float max_distance);
  static std::vector<LevelWalk> CalculateWalks(const GaussianRayIndex& index,
                                               const Eigen::Vector3f& origin,
                                               const Eigen::Vector3f& direction);
  static std::size_t CalculateNearestWalk(const std::vector<LevelWalk>& walks);
  static void ApplyCellHits(const GaussianRayIndex& index, const LevelWalk& walk,
                            const Eigen::Vector3f& origin, const Eigen::Vector3f& direction,
                            float max_distance, std::vector<RayHit>* pending);
  static bool IsHitInCell(const Eigen::Vector3f& point, const LevelWalk& walk);
  static void AdvanceWalk(LevelWalk* walk);
  static void ApplyHitsBefore(float frontier, std::vector<RayHit>* pending, Composite* composite);
  static bool IsLaterHit(const RayHit& left, const RayHit& right);
  static float CalculateContinuousDepth(const std::vector<RayHit>& taken,
                                        const std::vector<RayHit>& pending);
  static float CalculateTransmittance(const std::vector<RayHit>& taken,
                                      const std::vector<RayHit>& pending, float distance);
  static float CalculateHitShare(const RayHit& hit, float distance);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SPLATTING_GAUSSIAN_RAY_DEPTH_CALCULATOR_H_
