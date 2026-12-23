#ifndef CORE_IO_PATH_TEMPORARY_SIBLING_PATH_CALCULATOR_H_
#define CORE_IO_PATH_TEMPORARY_SIBLING_PATH_CALCULATOR_H_

#include <cstddef>
#include <filesystem>

namespace phase::core::io {

class TemporarySiblingPathCalculator {
 public:
  static std::filesystem::path Run(const std::filesystem::path& path);

 private:
  static constexpr std::uint64_t kHexDigitMask_ = 0xF;
  static constexpr int kHexDigitBits_ = 4;
  static constexpr std::size_t kSuffixDigits_ = 16;
  static constexpr char kHexDigits_[] = "0123456789abcdef";
};

}  // namespace phase::core::io

#endif  // CORE_IO_PATH_TEMPORARY_SIBLING_PATH_CALCULATOR_H_
