#ifndef DOMAIN_SPLAT_PROJECTED_SPLAT_H_
#define DOMAIN_SPLAT_PROJECTED_SPLAT_H_

#include <vector>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::domain::splat {

class GaussianScreenExtent {
 public:
  bool IsValid() const;

  const Eigen::Vector2i& pixel_min() const;
  Eigen::Vector2i& pixel_min();
  void set_pixel_min(const Eigen::Vector2i& pixel_min);
  const Eigen::Vector2i& pixel_max() const;
  Eigen::Vector2i& pixel_max();
  void set_pixel_max(const Eigen::Vector2i& pixel_max);
  const Eigen::Vector2i& tile_min() const;
  Eigen::Vector2i& tile_min();
  void set_tile_min(const Eigen::Vector2i& tile_min);
  const Eigen::Vector2i& tile_max() const;
  Eigen::Vector2i& tile_max();
  void set_tile_max(const Eigen::Vector2i& tile_max);
  bool is_visible() const;
  void set_is_visible(bool is_visible);

 private:
  Eigen::Vector2i pixel_min_ = Eigen::Vector2i::Zero();
  Eigen::Vector2i pixel_max_ = Eigen::Vector2i::Zero();
  Eigen::Vector2i tile_min_ = Eigen::Vector2i::Zero();
  Eigen::Vector2i tile_max_ = Eigen::Vector2i::Zero();
  bool is_visible_ = false;
};

class ProjectedSplat {
 public:
  bool IsValid() const;

  const Eigen::Vector2f& mean_pixel() const;
  Eigen::Vector2f& mean_pixel();
  void set_mean_pixel(const Eigen::Vector2f& mean_pixel);
  const Eigen::Vector3f& conic() const;
  Eigen::Vector3f& conic();
  void set_conic(const Eigen::Vector3f& conic);
  float opacity() const;
  void set_opacity(float opacity);
  float opacity_compensation() const;
  void set_opacity_compensation(float opacity_compensation);
  const Eigen::Vector3f& color() const;
  Eigen::Vector3f& color();
  void set_color(const Eigen::Vector3f& color);
  float depth() const;
  void set_depth(float depth);
  const GaussianScreenExtent& extent() const;
  GaussianScreenExtent& extent();
  void set_extent(const GaussianScreenExtent& extent);
  bool is_visible() const;
  void set_is_visible(bool is_visible);

 private:
  Eigen::Vector2f mean_pixel_ = Eigen::Vector2f::Zero();
  Eigen::Vector3f conic_ = Eigen::Vector3f::Zero();
  float opacity_ = 0.0f;
  float opacity_compensation_ = 0.0f;
  Eigen::Vector3f color_ = Eigen::Vector3f::Zero();
  float depth_ = 0.0f;
  GaussianScreenExtent extent_;
  bool is_visible_ = false;
};

class RasterizationCache {
 public:
  bool IsValid() const;

  int image_width() const;
  void set_image_width(int image_width);
  int image_height() const;
  void set_image_height(int image_height);
  const std::vector<ProjectedSplat>& projected_splats() const;
  std::vector<ProjectedSplat>& projected_splats();
  void set_projected_splats(const std::vector<ProjectedSplat>& projected_splats);
  const std::vector<int>& depth_sorted_splats() const;
  std::vector<int>& depth_sorted_splats();
  void set_depth_sorted_splats(const std::vector<int>& depth_sorted_splats);
  const std::vector<int>& pixel_list_offsets() const;
  std::vector<int>& pixel_list_offsets();
  void set_pixel_list_offsets(const std::vector<int>& pixel_list_offsets);
  const std::vector<int>& pixel_list_splats() const;
  std::vector<int>& pixel_list_splats();
  void set_pixel_list_splats(const std::vector<int>& pixel_list_splats);
  const std::vector<int>& processed_counts() const;
  std::vector<int>& processed_counts();
  void set_processed_counts(const std::vector<int>& processed_counts);
  const Eigen::MatrixXf& final_transmittance() const;
  Eigen::MatrixXf& final_transmittance();
  void set_final_transmittance(const Eigen::MatrixXf& final_transmittance);

 private:
  int image_width_ = 0;
  int image_height_ = 0;
  std::vector<ProjectedSplat> projected_splats_;
  std::vector<int> depth_sorted_splats_;
  std::vector<int> pixel_list_offsets_;
  std::vector<int> pixel_list_splats_;
  std::vector<int> processed_counts_;
  Eigen::MatrixXf final_transmittance_;
};

}  // namespace phase::domain::splat

#endif  // DOMAIN_SPLAT_PROJECTED_SPLAT_H_
