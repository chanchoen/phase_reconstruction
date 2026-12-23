#ifndef INFRASTRUCTURE_VULKAN_PIPELINE_SPIRV_WORKGROUP_SIZE_CALCULATOR_H_
#define INFRASTRUCTURE_VULKAN_PIPELINE_SPIRV_WORKGROUP_SIZE_CALCULATOR_H_

#include <cstddef>
#include <cstdint>

namespace phase::infrastructure::vulkan {

class SpirvWorkgroupSize {
 public:
  constexpr SpirvWorkgroupSize() = default;
  constexpr SpirvWorkgroupSize(std::uint32_t x, std::uint32_t y, std::uint32_t z)
      : x_(x), y_(y), z_(z) {}
  constexpr bool Equals(std::uint32_t width, std::uint32_t height = 1) const {
    return x_ == width && y_ == height && z_ == 1;
  }
  constexpr std::uint32_t x() const { return x_; }
  constexpr std::uint32_t y() const { return y_; }
  constexpr std::uint32_t z() const { return z_; }

 private:
  std::uint32_t x_ = 0;
  std::uint32_t y_ = 0;
  std::uint32_t z_ = 0;
};

class SpirvWorkgroupSizeCalculator {
 public:
  template <std::size_t kCount>
  static constexpr SpirvWorkgroupSize Run(const std::uint32_t (&words)[kCount]) {
    if (kCount < kHeaderWordCount_ || words[0] != kMagicNumber_) {
      return {};
    }
    std::size_t index = kHeaderWordCount_;
    while (index < kCount) {
      const std::size_t word_count = words[index] >> 16;
      const std::uint32_t opcode = words[index] & 0xFFFFu;
      if (word_count == 0 || !IsBeforeDebugSection(opcode)) {
        return {};
      }
      if (opcode == kOpExecutionMode_ && word_count == kLocalSizeWordCount_ &&
          index + word_count <= kCount && words[index + 2] == kExecutionModeLocalSize_) {
        return {words[index + 3], words[index + 4], words[index + 5]};
      }
      index += word_count;
    }
    return {};
  }

 private:
  static constexpr bool IsBeforeDebugSection(std::uint32_t opcode) {
    return opcode == kOpExtension_ || opcode == kOpExtInstImport_ || opcode == kOpMemoryModel_ ||
           opcode == kOpEntryPoint_ || opcode == kOpExecutionMode_ || opcode == kOpCapability_ ||
           opcode == kOpExecutionModeId_;
  }

  static constexpr std::uint32_t kMagicNumber_ = 0x07230203u;
  static constexpr std::size_t kHeaderWordCount_ = 5;
  static constexpr std::uint32_t kOpExtension_ = 10;
  static constexpr std::uint32_t kOpExtInstImport_ = 11;
  static constexpr std::uint32_t kOpMemoryModel_ = 14;
  static constexpr std::uint32_t kOpEntryPoint_ = 15;
  static constexpr std::uint32_t kOpExecutionMode_ = 16;
  static constexpr std::uint32_t kOpCapability_ = 17;
  static constexpr std::uint32_t kOpExecutionModeId_ = 331;
  static constexpr std::uint32_t kExecutionModeLocalSize_ = 17;
  static constexpr std::size_t kLocalSizeWordCount_ = 6;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_PIPELINE_SPIRV_WORKGROUP_SIZE_CALCULATOR_H_
