#include "domain/splat/splat_contributions.h"

namespace phase::domain::splat {

const std::vector<std::map<std::uint32_t, float>>& SplatContributions::label_weights() const {
  return label_weights_;
}

std::vector<std::map<std::uint32_t, float>>& SplatContributions::label_weights() {
  return label_weights_;
}

void SplatContributions::set_label_weights(
    const std::vector<std::map<std::uint32_t, float>>& label_weights) {
  label_weights_ = label_weights;
}

const Eigen::VectorXf& SplatContributions::total_weight() const {
  return total_weight_;
}

Eigen::VectorXf& SplatContributions::total_weight() {
  return total_weight_;
}

void SplatContributions::set_total_weight(const Eigen::VectorXf& total_weight) {
  total_weight_ = total_weight;
}

const Eigen::MatrixXf& SplatContributions::expected_depth() const {
  return expected_depth_;
}

Eigen::MatrixXf& SplatContributions::expected_depth() {
  return expected_depth_;
}

void SplatContributions::set_expected_depth(const Eigen::MatrixXf& expected_depth) {
  expected_depth_ = expected_depth;
}

const Eigen::MatrixXf& SplatContributions::alpha() const {
  return alpha_;
}

Eigen::MatrixXf& SplatContributions::alpha() {
  return alpha_;
}

void SplatContributions::set_alpha(const Eigen::MatrixXf& alpha) {
  alpha_ = alpha;
}

const Eigen::MatrixXf& SplatContributions::ray_median_depth() const {
  return ray_median_depth_;
}

Eigen::MatrixXf& SplatContributions::ray_median_depth() {
  return ray_median_depth_;
}

void SplatContributions::set_ray_median_depth(const Eigen::MatrixXf& ray_median_depth) {
  ray_median_depth_ = ray_median_depth;
}

const Eigen::MatrixXi& SplatContributions::dominant_label() const {
  return dominant_label_;
}

Eigen::MatrixXi& SplatContributions::dominant_label() {
  return dominant_label_;
}

void SplatContributions::set_dominant_label(const Eigen::MatrixXi& dominant_label) {
  dominant_label_ = dominant_label;
}

const Eigen::MatrixXf& SplatContributions::dominant_weight() const {
  return dominant_weight_;
}

Eigen::MatrixXf& SplatContributions::dominant_weight() {
  return dominant_weight_;
}

void SplatContributions::set_dominant_weight(const Eigen::MatrixXf& dominant_weight) {
  dominant_weight_ = dominant_weight;
}

}  // namespace phase::domain::splat
