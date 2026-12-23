#ifndef CORE_IO_COMPRESSION_LZ4_BLOCK_CONVERTER_H_
#define CORE_IO_COMPRESSION_LZ4_BLOCK_CONVERTER_H_

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace phase::core::io {

class Lz4BlockConverter {
 public:
  static std::optional<std::vector<std::uint8_t>> Run(std::span<const std::uint8_t> block,
                                                      std::size_t max_output_size);

 private:
  static constexpr std::size_t kMaxBytesPerInputByte_ = 255;
  static constexpr std::size_t kOutputSlack_ = 64;
};

}  // namespace phase::core::io

#endif  // CORE_IO_COMPRESSION_LZ4_BLOCK_CONVERTER_H_
