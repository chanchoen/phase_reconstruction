#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PRESENTATION_SCENE_GENERATOR_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PRESENTATION_SCENE_GENERATOR_H_

#include <vector>

#include "domain/splat/gaussian_set.h"

namespace phase::infrastructure::splat {

class SplatPresentationScene {
 public:
  const std::vector<domain::splat::GaussianSet>& parts() const;
  std::vector<domain::splat::GaussianSet>& parts();
  void set_parts(const std::vector<domain::splat::GaussianSet>& parts);
  const std::vector<int>& first_indices() const;
  std::vector<int>& first_indices();
  void set_first_indices(const std::vector<int>& first_indices);
  int gaussian_count() const;
  void set_gaussian_count(int gaussian_count);

 private:
  std::vector<domain::splat::GaussianSet> parts_;
  std::vector<int> first_indices_;
  int gaussian_count_ = 0;
};

class SplatPresentationSceneGenerator {
 public:
  static SplatPresentationScene Run(const domain::splat::GaussianSet& gaussians);
  static SplatPresentationScene Run(const domain::splat::GaussianSet& gaussians, int part_count);
  static int PartCount(int gaussian_count, int hardware_thread_count);

 private:
  static constexpr int kMinGaussiansPerPart_ = 4096;
  static constexpr int kMaxPartCount_ = 16;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PRESENTATION_SCENE_GENERATOR_H_
