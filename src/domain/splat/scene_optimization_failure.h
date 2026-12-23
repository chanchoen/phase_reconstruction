#ifndef DOMAIN_SPLAT_SCENE_OPTIMIZATION_FAILURE_H_
#define DOMAIN_SPLAT_SCENE_OPTIMIZATION_FAILURE_H_

namespace phase::domain::splat {

enum class SceneOptimizationFailure {
  kInvalidInitialGaussians,
  kNoViews,
  kInvalidViewTarget,
  kInvalidLossWeight,
  kSettingsOutOfRange,
  kViewWithoutTarget,
  kUnreadableTarget,
  kRenderRejected,
  kRasterizationCacheMismatch,
  kInvalidPoseUpdate,
};

}  // namespace phase::domain::splat

#endif  // DOMAIN_SPLAT_SCENE_OPTIMIZATION_FAILURE_H_
