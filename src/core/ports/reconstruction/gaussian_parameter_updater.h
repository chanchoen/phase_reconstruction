#ifndef CORE_PORTS_RECONSTRUCTION_GAUSSIAN_PARAMETER_UPDATER_H_
#define CORE_PORTS_RECONSTRUCTION_GAUSSIAN_PARAMETER_UPDATER_H_

#include <cstdint>
#include <string>
#include <vector>

#include "domain/frame/pinhole_camera.h"
#include "domain/splat/adam_optimizer_state.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/gaussian_set_gradients.h"
#include "domain/splat/optimization_settings.h"

namespace phase::core::ports {
class StructureDensifyRequest {
 public:
  bool is_structure_tick() const;
  void set_is_structure_tick(bool is_structure_tick);
  int max_gaussian_count() const;
  void set_max_gaussian_count(int max_gaussian_count);
  float gradient_threshold() const;
  void set_gradient_threshold(float gradient_threshold);
  float structure_gradient_threshold() const;
  void set_structure_gradient_threshold(float structure_gradient_threshold);
  float split_ratio() const;
  void set_split_ratio(float split_ratio);
  float prune_ratio() const;
  void set_prune_ratio(float prune_ratio);
  float split_power() const;
  void set_split_power(float split_power);
  int max_split_factor() const;
  void set_max_split_factor(int max_split_factor);
  float child_scale_power() const;
  void set_child_scale_power(float child_scale_power);
  float min_opacity() const;
  void set_min_opacity(float min_opacity);
  float opacity_cap() const;
  void set_opacity_cap(float opacity_cap);
  float dense_scale() const;
  void set_dense_scale(float dense_scale);
  float big_scale() const;
  void set_big_scale(float big_scale);
  std::uint32_t seed() const;
  void set_seed(std::uint32_t seed);

 private:
  bool is_structure_tick_ = false;
  int max_gaussian_count_ = 0;
  float gradient_threshold_ = 0.0f;
  float structure_gradient_threshold_ = 0.0f;
  float split_ratio_ = 0.0f;
  float prune_ratio_ = 0.0f;
  float split_power_ = 0.5f;
  int max_split_factor_ = 2;
  float child_scale_power_ = 1.0f;
  float min_opacity_ = 0.005f;
  float opacity_cap_ = 1.0f;
  float dense_scale_ = 0.0f;
  float big_scale_ = 0.0f;
  std::uint32_t seed_ = 0;
};

class StructureDensifyOutcome {
 public:
  int gaussian_count() const;
  void set_gaussian_count(int gaussian_count);
  int pruned_count() const;
  void set_pruned_count(int pruned_count);
  int added_count() const;
  void set_added_count(int added_count);
  int grown_count() const;
  void set_grown_count(int grown_count);
  int requested_added_count() const;
  void set_requested_added_count(int requested_added_count);

 private:
  int gaussian_count_ = 0;
  int pruned_count_ = 0;
  int added_count_ = 0;
  int grown_count_ = 0;
  int requested_added_count_ = 0;
};

class GaussianParameterUpdater {
 public:
  virtual ~GaussianParameterUpdater() = default;

  virtual std::string backend_name() const = 0;

  virtual void Load(const domain::splat::GaussianSet& gaussians,
                    const domain::splat::AdamOptimizerState& state) = 0;

  virtual void Step(const domain::splat::GaussianSetGradients& gradients,
                    const domain::splat::OptimizationLearningRates& learning_rates) = 0;

  virtual void LimitShDegree(int sh_degree) = 0;

  virtual void ReadParameters(domain::splat::GaussianSet* gaussians) = 0;

  virtual void Read(domain::splat::GaussianSet* gaussians,
                    domain::splat::AdamOptimizerState* state) = 0;

  virtual void UpdateSmoothingFilter(const std::vector<domain::frame::PinholeCamera>& cameras) = 0;

  virtual StructureDensifyOutcome DensifyWithStructure(const StructureDensifyRequest& request) = 0;
  virtual void ResetOpacity(float decay) = 0;
  virtual StructureDensifyOutcome PruneByRemovalCost(float keep_fraction) = 0;

 protected:
  GaussianParameterUpdater() = default;
  GaussianParameterUpdater(const GaussianParameterUpdater&) = default;
  GaussianParameterUpdater& operator=(const GaussianParameterUpdater&) = default;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_RECONSTRUCTION_GAUSSIAN_PARAMETER_UPDATER_H_
