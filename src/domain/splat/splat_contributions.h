#ifndef DOMAIN_SPLAT_SPLAT_CONTRIBUTIONS_H_
#define DOMAIN_SPLAT_SPLAT_CONTRIBUTIONS_H_

#include <cstdint>
#include <map>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::domain::splat {

class SplatContributions {
 public:
  const std::vector<std::map<std::uint32_t, float>>& label_weights() const;
  std::vector<std::map<std::uint32_t, float>>& label_weights();
  void set_label_weights(const std::vector<std::map<std::uint32_t, float>>& label_weights);
  const Eigen::VectorXf& total_weight() const;
  Eigen::VectorXf& total_weight();
  void set_total_weight(const Eigen::VectorXf& total_weight);
  const Eigen::MatrixXf& expected_depth() const;
  Eigen::MatrixXf& expected_depth();
  void set_expected_depth(const Eigen::MatrixXf& expected_depth);
  const Eigen::MatrixXf& alpha() const;
  Eigen::MatrixXf& alpha();
  void set_alpha(const Eigen::MatrixXf& alpha);
  const Eigen::MatrixXf& ray_median_depth() const;
  Eigen::MatrixXf& ray_median_depth();
  void set_ray_median_depth(const Eigen::MatrixXf& ray_median_depth);
  const Eigen::MatrixXi& dominant_label() const;
  Eigen::MatrixXi& dominant_label();
  void set_dominant_label(const Eigen::MatrixXi& dominant_label);
  const Eigen::MatrixXf& dominant_weight() const;
  Eigen::MatrixXf& dominant_weight();
  void set_dominant_weight(const Eigen::MatrixXf& dominant_weight);

 private:
  std::vector<std::map<std::uint32_t, float>> label_weights_;
  Eigen::VectorXf total_weight_;
  Eigen::MatrixXf expected_depth_;
  Eigen::MatrixXf alpha_;
  Eigen::MatrixXf ray_median_depth_;
  Eigen::MatrixXi dominant_label_;
  Eigen::MatrixXf dominant_weight_;
};

}  // namespace phase::domain::splat

#endif  // DOMAIN_SPLAT_SPLAT_CONTRIBUTIONS_H_
