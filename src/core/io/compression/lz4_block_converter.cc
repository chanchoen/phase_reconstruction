#include "core/io/compression/lz4_block_converter.h"

#include <algorithm>
#include <limits>
#include <memory>

#include "wrapped_external/lz4_include.h"

namespace phase::core::io {

std::optional<std::vector<std::uint8_t>> Lz4BlockConverter::Run(std::span<const std::uint8_t> block,
                                                                std::size_t max_output_size) {
  if (block.empty()) {
    return std::vector<std::uint8_t>();
  }
  if (block.size() > static_cast<std::size_t>(LZ4_MAX_INPUT_SIZE)) {
    return std::nullopt;
  }
  const std::size_t bound = block.size() * kMaxBytesPerInputByte_ + kOutputSlack_;
  const std::size_t int_limit = static_cast<std::size_t>(std::numeric_limits<int>::max());
  const std::size_t capacity = std::min({max_output_size, bound, int_limit});
  const std::unique_ptr<std::uint8_t[]> buffer(
      new std::uint8_t[std::max<std::size_t>(capacity, 1)]);
  const int decoded = LZ4_decompress_safe(
      reinterpret_cast<const char*>(block.data()), reinterpret_cast<char*>(buffer.get()),
      static_cast<int>(block.size()), static_cast<int>(capacity));
  if (decoded < 0) {
    return std::nullopt;
  }
  return std::vector<std::uint8_t>(buffer.get(), buffer.get() + decoded);
}

}  // namespace phase::core::io
