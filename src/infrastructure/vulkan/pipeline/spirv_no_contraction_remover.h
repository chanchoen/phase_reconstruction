#ifndef INFRASTRUCTURE_VULKAN_PIPELINE_SPIRV_NO_CONTRACTION_REMOVER_H_
#define INFRASTRUCTURE_VULKAN_PIPELINE_SPIRV_NO_CONTRACTION_REMOVER_H_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "infrastructure/vulkan/pipeline/vulkan_shader_module.h"

namespace phase::infrastructure::vulkan {

class SpirvNoContractionRemover {
 public:
  static constexpr std::uint32_t kMagicNumber_ = 0x07230203u;
  static constexpr std::size_t kHeaderWordCount_ = 5;
  static constexpr std::uint32_t kOpDecorate_ = 71;
  static constexpr std::uint32_t kDecorationNoContraction_ = 42;
  static constexpr int kWordCountShift_ = 16;

  static std::vector<std::uint32_t> Run(const VulkanSpirv& spirv);

 private:
  static constexpr std::uint32_t kOpcodeMask_ = 0xffffu;
  static constexpr std::size_t kNoContractionWordCount_ = 3;
  static constexpr std::size_t kDecorationWord_ = 2;

  static std::vector<std::uint32_t> CopyWords(const VulkanSpirv& spirv);
  static bool IsNoContraction(const std::uint32_t* instruction, std::size_t word_count);
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_PIPELINE_SPIRV_NO_CONTRACTION_REMOVER_H_
