#ifndef DOMAIN_SPLAT_OPTIMIZATION_SETTINGS_H_
#define DOMAIN_SPLAT_OPTIMIZATION_SETTINGS_H_

#include <cstddef>
#include <cstdint>

#include "domain/splat/gaussian_set.h"
#include "domain/splat/render_settings.h"

namespace phase::domain::splat {
enum class OptimizationQuality {
  kDraft,
  kStandard,
  kHigh,
};

class OptimizationLearningRates {
 public:
  float position() const;
  void set_position(float position);
  float log_scale() const;
  void set_log_scale(float log_scale);
  float rotation() const;
  void set_rotation(float rotation);
  float logit_opacity() const;
  void set_logit_opacity(float logit_opacity);
  float sh_dc() const;
  void set_sh_dc(float sh_dc);
  float sh_rest() const;
  void set_sh_rest(float sh_rest);

 private:
  float position_ = 0.0f;
  float log_scale_ = 0.0f;
  float rotation_ = 0.0f;
  float logit_opacity_ = 0.0f;
  float sh_dc_ = 0.0f;
  float sh_rest_ = 0.0f;
};

class AdamHyperparameters {
 public:
  static constexpr float kBeta1_ = 0.9f;
  static constexpr float kBeta2_ = 0.999f;
  static constexpr float kEpsilon_ = 1e-15f;
};

class OptimizationSettings {
 public:
  static constexpr int kDefaultMaxGaussianCount_ = 1000000;

  int max_iterations() const;
  void set_max_iterations(int max_iterations);
  int max_gaussian_count() const;
  void set_max_gaussian_count(int max_gaussian_count);
  int max_sh_degree() const;
  void set_max_sh_degree(int max_sh_degree);
  std::uint32_t random_seed() const;
  void set_random_seed(std::uint32_t random_seed);
  bool enable_pose_refinement() const;
  void set_enable_pose_refinement(bool enable_pose_refinement);
  float pose_learning_rate() const;
  void set_pose_learning_rate(float pose_learning_rate);
  std::size_t memory_budget_bytes() const;
  void set_memory_budget_bytes(std::size_t memory_budget_bytes);
  double preview_interval_seconds() const;
  void set_preview_interval_seconds(double preview_interval_seconds);

 private:
  int max_iterations_ = 30000;
  int max_gaussian_count_ = kDefaultMaxGaussianCount_;
  int max_sh_degree_ = GaussianSet::kMaxShDegree_;
  std::uint32_t random_seed_ = 0;
  bool enable_pose_refinement_ = false;
  float pose_learning_rate_ = 1e-4f;
  std::size_t memory_budget_bytes_ = 0;
  double preview_interval_seconds_ = 0.0;
};

}  // namespace phase::domain::splat

#endif  // DOMAIN_SPLAT_OPTIMIZATION_SETTINGS_H_
