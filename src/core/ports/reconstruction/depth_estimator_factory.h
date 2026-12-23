#ifndef CORE_PORTS_RECONSTRUCTION_DEPTH_ESTIMATOR_FACTORY_H_
#define CORE_PORTS_RECONSTRUCTION_DEPTH_ESTIMATOR_FACTORY_H_

#include <memory>
#include <string>

#include "core/ports/reconstruction/depth_estimator.h"

namespace phase::core::ports {

class DepthModel {
 public:
  const std::shared_ptr<DepthEstimator>& estimator() const;
  void set_estimator(std::shared_ptr<DepthEstimator> estimator);
  const std::string& identity() const;
  void set_identity(const std::string& identity);
  const std::string& reason() const;
  void set_reason(const std::string& reason);

 private:
  std::shared_ptr<DepthEstimator> estimator_;
  std::string identity_;
  std::string reason_;
};

class DepthEstimatorFactory {
 public:
  virtual ~DepthEstimatorFactory() = default;

  virtual DepthModel Create() = 0;
  virtual std::string ModelIdentity() = 0;
  virtual void ReleaseModel() = 0;

 protected:
  DepthEstimatorFactory() = default;
  DepthEstimatorFactory(const DepthEstimatorFactory&) = default;
  DepthEstimatorFactory& operator=(const DepthEstimatorFactory&) = default;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_RECONSTRUCTION_DEPTH_ESTIMATOR_FACTORY_H_
