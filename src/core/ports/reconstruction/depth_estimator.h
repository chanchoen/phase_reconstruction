#ifndef CORE_PORTS_RECONSTRUCTION_DEPTH_ESTIMATOR_H_
#define CORE_PORTS_RECONSTRUCTION_DEPTH_ESTIMATOR_H_

#include <cstddef>
#include <memory>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/rgb_image.h"

namespace phase::core::ports {

class EstimatedDepth {
 public:
  const Eigen::MatrixXf& depth() const;
  Eigen::MatrixXf& depth();
  void set_depth(const Eigen::MatrixXf& depth);
  const Eigen::MatrixXf& confidence() const;
  Eigen::MatrixXf& confidence();
  void set_confidence(const Eigen::MatrixXf& confidence);

 private:
  Eigen::MatrixXf depth_;
  Eigen::MatrixXf confidence_;
};

class DepthEstimator {
 public:
  virtual ~DepthEstimator() = default;

  std::vector<EstimatedDepth> Estimate(
      const std::vector<std::shared_ptr<const domain::frame::RgbImage>>& images);

  static constexpr std::size_t kViewsPerCall_ = 4;

 protected:
  DepthEstimator() = default;
  DepthEstimator(const DepthEstimator&) = default;
  DepthEstimator& operator=(const DepthEstimator&) = default;

 private:
  virtual std::vector<EstimatedDepth> EstimateBackend(
      const std::vector<std::shared_ptr<const domain::frame::RgbImage>>& images) = 0;
  static bool HasValidImages(
      const std::vector<std::shared_ptr<const domain::frame::RgbImage>>& images);
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_RECONSTRUCTION_DEPTH_ESTIMATOR_H_
