#include "infrastructure/vulkan/pipeline/spirv_no_contraction_remover.h"

namespace phase::infrastructure::vulkan {

std::vector<std::uint32_t> SpirvNoContractionRemover::Run(const VulkanSpirv& spirv) {
  if (spirv.word_count() < kHeaderWordCount_ || spirv.words()[0] != kMagicNumber_) {
    return CopyWords(spirv);
  }
  std::vector<std::uint32_t> kept(spirv.words(), spirv.words() + kHeaderWordCount_);
  kept.reserve(spirv.word_count());
  std::size_t position = kHeaderWordCount_;
  while (position < spirv.word_count()) {
    const std::uint32_t* instruction = spirv.words() + position;
    const std::size_t word_count = instruction[0] >> kWordCountShift_;
    if (word_count == 0 || word_count > spirv.word_count() - position) {
      return CopyWords(spirv);
    }
    if (!IsNoContraction(instruction, word_count)) {
      kept.insert(kept.end(), instruction, instruction + word_count);
    }
    position += word_count;
  }
  return kept;
}

std::vector<std::uint32_t> SpirvNoContractionRemover::CopyWords(const VulkanSpirv& spirv) {
  if (spirv.words() == nullptr) {
    return {};
  }
  return std::vector<std::uint32_t>(spirv.words(), spirv.words() + spirv.word_count());
}

bool SpirvNoContractionRemover::IsNoContraction(const std::uint32_t* instruction,
                                                std::size_t word_count) {
  return (instruction[0] & kOpcodeMask_) == kOpDecorate_ &&
         word_count == kNoContractionWordCount_ &&
         instruction[kDecorationWord_] == kDecorationNoContraction_;
}

}  // namespace phase::infrastructure::vulkan
