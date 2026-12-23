#include "core/ports/reconstruction/depth_estimator_factory.h"

#include <utility>

namespace phase::core::ports {

const std::shared_ptr<DepthEstimator>& DepthModel::estimator() const {
  return estimator_;
}

void DepthModel::set_estimator(std::shared_ptr<DepthEstimator> estimator) {
  estimator_ = std::move(estimator);
}

const std::string& DepthModel::identity() const {
  return identity_;
}

void DepthModel::set_identity(const std::string& identity) {
  identity_ = identity;
}

const std::string& DepthModel::reason() const {
  return reason_;
}

void DepthModel::set_reason(const std::string& reason) {
  reason_ = reason;
}

}  // namespace phase::core::ports
