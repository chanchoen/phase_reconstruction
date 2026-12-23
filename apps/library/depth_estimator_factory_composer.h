#ifndef APPS_LIBRARY_DEPTH_ESTIMATOR_FACTORY_COMPOSER_H_
#define APPS_LIBRARY_DEPTH_ESTIMATOR_FACTORY_COMPOSER_H_

#include <filesystem>
#include <memory>

#include "core/ports/reconstruction/depth_estimator_factory.h"

namespace phase::apps::library {

class DepthEstimatorFactoryComposer {
 public:
  static std::shared_ptr<core::ports::DepthEstimatorFactory> Run(
      const std::filesystem::path& models_directory);

  static constexpr const char* kDepthModelFolder_ = "depth_anything";
};

}  // namespace phase::apps::library

#endif  // APPS_LIBRARY_DEPTH_ESTIMATOR_FACTORY_COMPOSER_H_
