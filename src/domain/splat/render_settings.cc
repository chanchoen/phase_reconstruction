#include "domain/splat/render_settings.h"

namespace phase::domain::splat {

bool RenderSettings::IsValid() const {
  return image_width_ > 0 && image_height_ > 0 && min_alpha_ >= 0.0f && max_alpha_ > 0.0f &&
         max_alpha_ <= 1.0f && transmittance_epsilon_ >= 0.0f && max_sh_degree_ >= 0 &&
         background_rgb_.allFinite();
}

int RenderSettings::image_width() const {
  return image_width_;
}

void RenderSettings::set_image_width(int image_width) {
  image_width_ = image_width;
}

int RenderSettings::image_height() const {
  return image_height_;
}

void RenderSettings::set_image_height(int image_height) {
  image_height_ = image_height;
}

const Eigen::Vector3f& RenderSettings::background_rgb() const {
  return background_rgb_;
}

Eigen::Vector3f& RenderSettings::background_rgb() {
  return background_rgb_;
}

void RenderSettings::set_background_rgb(const Eigen::Vector3f& background_rgb) {
  background_rgb_ = background_rgb;
}

float RenderSettings::min_alpha() const {
  return min_alpha_;
}

void RenderSettings::set_min_alpha(float min_alpha) {
  min_alpha_ = min_alpha;
}

float RenderSettings::max_alpha() const {
  return max_alpha_;
}

void RenderSettings::set_max_alpha(float max_alpha) {
  max_alpha_ = max_alpha;
}

float RenderSettings::transmittance_epsilon() const {
  return transmittance_epsilon_;
}

void RenderSettings::set_transmittance_epsilon(float transmittance_epsilon) {
  transmittance_epsilon_ = transmittance_epsilon;
}

int RenderSettings::max_sh_degree() const {
  return max_sh_degree_;
}

void RenderSettings::set_max_sh_degree(int max_sh_degree) {
  max_sh_degree_ = max_sh_degree;
}

bool RenderSettings::collects_densify_gradients() const {
  return collects_densify_gradients_;
}

void RenderSettings::set_collects_densify_gradients(bool collects_densify_gradients) {
  collects_densify_gradients_ = collects_densify_gradients;
}

bool RenderSettings::collects_removal_cost() const {
  return collects_removal_cost_;
}

void RenderSettings::set_collects_removal_cost(bool collects_removal_cost) {
  collects_removal_cost_ = collects_removal_cost;
}

bool RenderSettings::collects_camera_pose_gradient() const {
  return collects_camera_pose_gradient_;
}

void RenderSettings::set_collects_camera_pose_gradient(bool collects_camera_pose_gradient) {
  collects_camera_pose_gradient_ = collects_camera_pose_gradient;
}

bool RenderSettings::scores_structure() const {
  return scores_structure_;
}

void RenderSettings::set_scores_structure(bool scores_structure) {
  scores_structure_ = scores_structure;
}

float RenderSettings::structure_min_opacity() const {
  return structure_min_opacity_;
}

void RenderSettings::set_structure_min_opacity(float structure_min_opacity) {
  structure_min_opacity_ = structure_min_opacity;
}

float RenderSettings::structure_view_gradient() const {
  return structure_view_gradient_;
}

void RenderSettings::set_structure_view_gradient(float structure_view_gradient) {
  structure_view_gradient_ = structure_view_gradient;
}

std::uint32_t RenderSettings::structure_seed() const {
  return structure_seed_;
}

void RenderSettings::set_structure_seed(std::uint32_t structure_seed) {
  structure_seed_ = structure_seed;
}

}  // namespace phase::domain::splat
