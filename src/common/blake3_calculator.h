#ifndef COMMON_BLAKE3_CALCULATOR_H_
#define COMMON_BLAKE3_CALCULATOR_H_

#include <array>
#include <cstddef>
#include <istream>
#include <string>
#include <string_view>

namespace phase::common {

class Blake3Calculator {
 public:
  static std::string Run(std::string_view bytes);
  static std::string Run(std::istream& stream);

  static constexpr std::size_t kDigestBytes_ = 32;

 private:
  static std::string Hex(const std::array<unsigned char, kDigestBytes_>& digest);

  static constexpr std::size_t kChunkBytes_ = 1 << 16;
  static constexpr std::string_view kHexDigits_ = "0123456789abcdef";
  static constexpr int kHexDigitBits_ = 4;
  static constexpr unsigned kHexDigitMask_ = 0x0Fu;
};

}  // namespace phase::common

#endif  // COMMON_BLAKE3_CALCULATOR_H_
