#include "core/io/path/temporary_sibling_path_calculator.h"

#include <cstddef>
#include <cstdint>
#include <random>
#include <string>

namespace phase::core::io {

std::filesystem::path TemporarySiblingPathCalculator::Run(const std::filesystem::path& path) {
  std::random_device device;
  const std::uint64_t value = (static_cast<std::uint64_t>(device()) << 32) ^ device();
  std::string suffix(kSuffixDigits_, '0');
  for (std::size_t digit = 0; digit < kSuffixDigits_; ++digit) {
    suffix[digit] =
        kHexDigits_[(value >> (kHexDigitBits_ * (kSuffixDigits_ - 1 - digit))) & kHexDigitMask_];
  }
  std::filesystem::path name(".");
  name += path.stem();
  name += ".tmp-" + suffix;
  name += path.extension();
  return path.parent_path() / name;
}

}  // namespace phase::core::io
