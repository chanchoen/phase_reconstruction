#include "domain/splat/projected_splat.h"

#include <cstddef>

namespace phase::domain::splat {

bool GaussianScreenExtent::IsValid() const {
  return !is_visible_ || ((pixel_min_.array() <= pixel_max_.array()).all() &&
                          (tile_min_.array() <= tile_max_.array()).all());
}

const Eigen::Vector2i& GaussianScreenExtent::pixel_min() const {
  return pixel_min_;
}

Eigen::Vector2i& GaussianScreenExtent::pixel_min() {
  return pixel_min_;
}

void GaussianScreenExtent::set_pixel_min(const Eigen::Vector2i& pixel_min) {
  pixel_min_ = pixel_min;
}

const Eigen::Vector2i& GaussianScreenExtent::pixel_max() const {
  return pixel_max_;
}

Eigen::Vector2i& GaussianScreenExtent::pixel_max() {
  return pixel_max_;
}

void GaussianScreenExtent::set_pixel_max(const Eigen::Vector2i& pixel_max) {
  pixel_max_ = pixel_max;
}

const Eigen::Vector2i& GaussianScreenExtent::tile_min() const {
  return tile_min_;
}

Eigen::Vector2i& GaussianScreenExtent::tile_min() {
  return tile_min_;
}

void GaussianScreenExtent::set_tile_min(const Eigen::Vector2i& tile_min) {
  tile_min_ = tile_min;
}

const Eigen::Vector2i& GaussianScreenExtent::tile_max() const {
  return tile_max_;
}

Eigen::Vector2i& GaussianScreenExtent::tile_max() {
  return tile_max_;
}

void GaussianScreenExtent::set_tile_max(const Eigen::Vector2i& tile_max) {
  tile_max_ = tile_max;
}

bool GaussianScreenExtent::is_visible() const {
  return is_visible_;
}

void GaussianScreenExtent::set_is_visible(bool is_visible) {
  is_visible_ = is_visible;
}

bool ProjectedSplat::IsValid() const {
  return !is_visible_ || (mean_pixel_.allFinite() && conic_.allFinite() && extent_.IsValid());
}

const Eigen::Vector2f& ProjectedSplat::mean_pixel() const {
  return mean_pixel_;
}

Eigen::Vector2f& ProjectedSplat::mean_pixel() {
  return mean_pixel_;
}

void ProjectedSplat::set_mean_pixel(const Eigen::Vector2f& mean_pixel) {
  mean_pixel_ = mean_pixel;
}

const Eigen::Vector3f& ProjectedSplat::conic() const {
  return conic_;
}

Eigen::Vector3f& ProjectedSplat::conic() {
  return conic_;
}

void ProjectedSplat::set_conic(const Eigen::Vector3f& conic) {
  conic_ = conic;
}

float ProjectedSplat::opacity() const {
  return opacity_;
}

void ProjectedSplat::set_opacity(float opacity) {
  opacity_ = opacity;
}

float ProjectedSplat::opacity_compensation() const {
  return opacity_compensation_;
}

void ProjectedSplat::set_opacity_compensation(float opacity_compensation) {
  opacity_compensation_ = opacity_compensation;
}

const Eigen::Vector3f& ProjectedSplat::color() const {
  return color_;
}

Eigen::Vector3f& ProjectedSplat::color() {
  return color_;
}

void ProjectedSplat::set_color(const Eigen::Vector3f& color) {
  color_ = color;
}

float ProjectedSplat::depth() const {
  return depth_;
}

void ProjectedSplat::set_depth(float depth) {
  depth_ = depth;
}

const GaussianScreenExtent& ProjectedSplat::extent() const {
  return extent_;
}

GaussianScreenExtent& ProjectedSplat::extent() {
  return extent_;
}

void ProjectedSplat::set_extent(const GaussianScreenExtent& extent) {
  extent_ = extent;
}

bool ProjectedSplat::is_visible() const {
  return is_visible_;
}

void ProjectedSplat::set_is_visible(bool is_visible) {
  is_visible_ = is_visible;
}

bool RasterizationCache::IsValid() const {
  const std::size_t pixel_count =
      static_cast<std::size_t>(image_width_) * static_cast<std::size_t>(image_height_);
  return image_width_ >= 0 && image_height_ >= 0 &&
         depth_sorted_splats_.size() <= projected_splats_.size() &&
         (pixel_list_offsets_.empty() || pixel_list_offsets_.size() == pixel_count + 1) &&
         (processed_counts_.empty() || processed_counts_.size() == pixel_count);
}

int RasterizationCache::image_width() const {
  return image_width_;
}

void RasterizationCache::set_image_width(int image_width) {
  image_width_ = image_width;
}

int RasterizationCache::image_height() const {
  return image_height_;
}

void RasterizationCache::set_image_height(int image_height) {
  image_height_ = image_height;
}

const std::vector<ProjectedSplat>& RasterizationCache::projected_splats() const {
  return projected_splats_;
}

std::vector<ProjectedSplat>& RasterizationCache::projected_splats() {
  return projected_splats_;
}

void RasterizationCache::set_projected_splats(const std::vector<ProjectedSplat>& projected_splats) {
  projected_splats_ = projected_splats;
}

const std::vector<int>& RasterizationCache::depth_sorted_splats() const {
  return depth_sorted_splats_;
}

std::vector<int>& RasterizationCache::depth_sorted_splats() {
  return depth_sorted_splats_;
}

void RasterizationCache::set_depth_sorted_splats(const std::vector<int>& depth_sorted_splats) {
  depth_sorted_splats_ = depth_sorted_splats;
}

const std::vector<int>& RasterizationCache::pixel_list_offsets() const {
  return pixel_list_offsets_;
}

std::vector<int>& RasterizationCache::pixel_list_offsets() {
  return pixel_list_offsets_;
}

void RasterizationCache::set_pixel_list_offsets(const std::vector<int>& pixel_list_offsets) {
  pixel_list_offsets_ = pixel_list_offsets;
}

const std::vector<int>& RasterizationCache::pixel_list_splats() const {
  return pixel_list_splats_;
}

std::vector<int>& RasterizationCache::pixel_list_splats() {
  return pixel_list_splats_;
}

void RasterizationCache::set_pixel_list_splats(const std::vector<int>& pixel_list_splats) {
  pixel_list_splats_ = pixel_list_splats;
}

const std::vector<int>& RasterizationCache::processed_counts() const {
  return processed_counts_;
}

std::vector<int>& RasterizationCache::processed_counts() {
  return processed_counts_;
}

void RasterizationCache::set_processed_counts(const std::vector<int>& processed_counts) {
  processed_counts_ = processed_counts;
}

const Eigen::MatrixXf& RasterizationCache::final_transmittance() const {
  return final_transmittance_;
}

Eigen::MatrixXf& RasterizationCache::final_transmittance() {
  return final_transmittance_;
}

void RasterizationCache::set_final_transmittance(const Eigen::MatrixXf& final_transmittance) {
  final_transmittance_ = final_transmittance;
}

}  // namespace phase::domain::splat
