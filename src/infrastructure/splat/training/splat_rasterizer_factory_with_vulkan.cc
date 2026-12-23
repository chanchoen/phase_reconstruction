#include "infrastructure/splat/training/splat_rasterizer_factory_with_vulkan.h"

#include <exception>

#include "infrastructure/splat/training/splat_rasterizer_with_vulkan.h"

namespace phase::infrastructure::splat {

std::shared_ptr<core::ports::SplatRasterizerBackend> SplatRasterizerFactoryWithVulkan::Create() {
  const std::lock_guard<std::mutex> lock(mutex_);
  if (rasterizer_ == nullptr) {
    try {
      rasterizer_ = SplatRasterizerWithVulkan::Create();
    } catch (const std::exception&) {
      return nullptr;
    }
  }
  return rasterizer_;
}

}  // namespace phase::infrastructure::splat
