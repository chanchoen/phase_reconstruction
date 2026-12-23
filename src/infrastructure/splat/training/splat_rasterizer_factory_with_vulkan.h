#ifndef INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_RASTERIZER_FACTORY_WITH_VULKAN_H_
#define INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_RASTERIZER_FACTORY_WITH_VULKAN_H_

#include <memory>
#include <mutex>

#include "core/ports/reconstruction/splat_rasterizer_factory.h"

namespace phase::infrastructure::splat {

class SplatRasterizerFactoryWithVulkan final : public core::ports::SplatRasterizerFactory {
 public:
  std::shared_ptr<core::ports::SplatRasterizerBackend> Create() override;

 private:
  std::mutex mutex_;
  std::shared_ptr<core::ports::SplatRasterizerBackend> rasterizer_;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_RASTERIZER_FACTORY_WITH_VULKAN_H_
