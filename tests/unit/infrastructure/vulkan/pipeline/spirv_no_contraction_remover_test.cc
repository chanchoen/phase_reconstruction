#include "infrastructure/vulkan/pipeline/spirv_no_contraction_remover.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

namespace phase::infrastructure::vulkan {

struct SpirvNoContractionRemoverValues {
  static constexpr std::uint32_t kOpDecorate_ = SpirvNoContractionRemover::kOpDecorate_;
  static constexpr std::uint32_t kOpFMul_ = 133;
  static constexpr std::uint32_t kDecorationRelaxedPrecision_ = 0;
  static constexpr std::uint32_t kDecorationBinding_ = 33;
  static constexpr std::uint32_t kDecorationNoContraction_ =
      SpirvNoContractionRemover::kDecorationNoContraction_;
  static constexpr std::uint32_t kVersion_ = 0x00010600u;
  static constexpr std::uint32_t kIdBound_ = 100;
};

static std::uint32_t Instruction(std::uint32_t word_count, std::uint32_t opcode) {
  return (word_count << SpirvNoContractionRemover::kWordCountShift_) | opcode;
}

static std::vector<std::uint32_t> Header(std::uint32_t magic_number) {
  return {magic_number, SpirvNoContractionRemoverValues::kVersion_, 0u,
          SpirvNoContractionRemoverValues::kIdBound_, 0u};
}

static std::vector<std::uint32_t> NoContraction(std::uint32_t target_id) {
  return {Instruction(3, SpirvNoContractionRemoverValues::kOpDecorate_), target_id,
          SpirvNoContractionRemoverValues::kDecorationNoContraction_};
}

static std::vector<std::uint32_t> Joined(const std::vector<std::vector<std::uint32_t>>& parts) {
  std::vector<std::uint32_t> words;
  for (const auto& part : parts) {
    words.insert(words.end(), part.begin(), part.end());
  }
  return words;
}

static VulkanSpirv View(const std::vector<std::uint32_t>& words) {
  return VulkanSpirv(words.data(), words.size());
}

TEST(SpirvNoContractionRemover, DropsOnlyNoContractionDecorations) {
  using Values = SpirvNoContractionRemoverValues;
  const std::vector<std::uint32_t> header = Header(SpirvNoContractionRemover::kMagicNumber_);
  const std::vector<std::uint32_t> relaxed_precision = {Instruction(3, Values::kOpDecorate_), 7u,
                                                        Values::kDecorationRelaxedPrecision_};
  const std::vector<std::uint32_t> no_contraction = NoContraction(9u);
  const std::vector<std::uint32_t> binding = {Instruction(4, Values::kOpDecorate_), 11u,
                                              Values::kDecorationBinding_, 2u};
  const std::vector<std::uint32_t> multiply = {Instruction(5, Values::kOpFMul_), 4u, 9u, 5u, 6u};
  const std::vector<std::uint32_t> module =
      Joined({header, relaxed_precision, no_contraction, binding, no_contraction, multiply});
  EXPECT_EQ(SpirvNoContractionRemover::Run(View(module)),
            Joined({header, relaxed_precision, binding, multiply}));
}

TEST(SpirvNoContractionRemover, ReturnsMalformedModulesUnchanged) {
  using Values = SpirvNoContractionRemoverValues;
  const std::vector<std::uint32_t> header = Header(SpirvNoContractionRemover::kMagicNumber_);
  const std::vector<std::uint32_t> bad_magic =
      Joined({Header(~SpirvNoContractionRemover::kMagicNumber_), NoContraction(9u)});
  EXPECT_EQ(SpirvNoContractionRemover::Run(View(bad_magic)), bad_magic);
  const std::vector<std::uint32_t> truncated =
      Joined({header, NoContraction(9u), {Instruction(9, Values::kOpFMul_), 1u}});
  EXPECT_EQ(SpirvNoContractionRemover::Run(View(truncated)), truncated);
  const std::vector<std::uint32_t> zero_length = Joined({header, {0u}});
  EXPECT_EQ(SpirvNoContractionRemover::Run(View(zero_length)), zero_length);
  EXPECT_TRUE(SpirvNoContractionRemover::Run(VulkanSpirv()).empty());
}

}  // namespace phase::infrastructure::vulkan
