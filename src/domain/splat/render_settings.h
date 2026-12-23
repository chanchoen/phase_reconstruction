#ifndef DOMAIN_SPLAT_RENDER_SETTINGS_H_
#define DOMAIN_SPLAT_RENDER_SETTINGS_H_

#include <cstdint>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::domain::splat {
class RenderSettings {
 public:
  bool IsValid() const;

  int image_width() const;
  void set_image_width(int image_width);
  int image_height() const;
  void set_image_height(int image_height);
  const Eigen::Vector3f& background_rgb() const;
  Eigen::Vector3f& background_rgb();
  void set_background_rgb(const Eigen::Vector3f& background_rgb);
  float min_alpha() const;
  void set_min_alpha(float min_alpha);
  float max_alpha() const;
  void set_max_alpha(float max_alpha);
  float transmittance_epsilon() const;
  void set_transmittance_epsilon(float transmittance_epsilon);
  int max_sh_degree() const;
  void set_max_sh_degree(int max_sh_degree);
  bool collects_densify_gradients() const;
  void set_collects_densify_gradients(bool collects_densify_gradients);
  bool collects_removal_cost() const;
  void set_collects_removal_cost(bool collects_removal_cost);
  bool collects_camera_pose_gradient() const;
  void set_collects_camera_pose_gradient(bool collects_camera_pose_gradient);
  bool scores_structure() const;
  void set_scores_structure(bool scores_structure);
  float structure_min_opacity() const;
  void set_structure_min_opacity(float structure_min_opacity);
  float structure_view_gradient() const;
  void set_structure_view_gradient(float structure_view_gradient);
  std::uint32_t structure_seed() const;
  void set_structure_seed(std::uint32_t structure_seed);

 private:
  int image_width_ = 0;
  int image_height_ = 0;
  Eigen::Vector3f background_rgb_ = Eigen::Vector3f::Zero();
  float min_alpha_ = 1.0f / 255.0f;
  float max_alpha_ = 0.99f;
  float transmittance_epsilon_ = 1e-4f;
  int max_sh_degree_ = 3;
  bool collects_densify_gradients_ = false;
  bool collects_removal_cost_ = false;
  bool collects_camera_pose_gradient_ = true;
  bool scores_structure_ = false;
  float structure_min_opacity_ = 0.1f;
  float structure_view_gradient_ = 0.0f;
  std::uint32_t structure_seed_ = 0;
};

}  // namespace phase::domain::splat

#endif  // DOMAIN_SPLAT_RENDER_SETTINGS_H_
