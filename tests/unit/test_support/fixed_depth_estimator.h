#ifndef TEST_UNIT_TEST_SUPPORT_FIXED_DEPTH_ESTIMATOR_H_
#define TEST_UNIT_TEST_SUPPORT_FIXED_DEPTH_ESTIMATOR_H_

#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/ports/reconstruction/depth_estimator.h"
#include "core/ports/reconstruction/depth_estimator_factory.h"

namespace phase::test_support {

class FixedDepthEstimator final : public core::ports::DepthEstimator {
 public:
  FixedDepthEstimator(int width, int height, float depth)
      : depth_(Eigen::MatrixXf::Constant(height, width, depth)),
        confidence_(Eigen::MatrixXf::Ones(height, width)) {}

  const std::vector<std::size_t>& call_sizes() const { return call_sizes_; }

 private:
  std::vector<core::ports::EstimatedDepth> EstimateBackend(
      const std::vector<std::shared_ptr<const domain::frame::RgbImage>>& images) override {
    call_sizes_.push_back(images.size());
    core::ports::EstimatedDepth estimate;
    estimate.set_depth(depth_);
    estimate.set_confidence(confidence_);
    return std::vector<core::ports::EstimatedDepth>(images.size(), estimate);
  }

  Eigen::MatrixXf depth_;
  Eigen::MatrixXf confidence_;
  std::vector<std::size_t> call_sizes_;
};

class FixedDepthEstimatorFactory final : public core::ports::DepthEstimatorFactory {
 public:
  FixedDepthEstimatorFactory(std::shared_ptr<core::ports::DepthEstimator> estimator,
                             std::string reason)
      : estimator_(std::move(estimator)), reason_(std::move(reason)) {}

  core::ports::DepthModel Create() override {
    core::ports::DepthModel model;
    model.set_estimator(estimator_);
    model.set_identity(ModelIdentity());
    model.set_reason(reason_);
    return model;
  }
  std::string ModelIdentity() override { return estimator_ != nullptr ? "fixed" : std::string(); }
  void ReleaseModel() override { ++release_count_; }

  int release_count() const { return release_count_; }

 private:
  std::shared_ptr<core::ports::DepthEstimator> estimator_;
  std::string reason_;
  int release_count_ = 0;
};

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_FIXED_DEPTH_ESTIMATOR_H_
