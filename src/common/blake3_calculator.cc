#include "common/blake3_calculator.h"

#include <stdexcept>
#include <vector>

#include "wrapped_external/blake3_include.h"

namespace phase::common {

static_assert(Blake3Calculator::kDigestBytes_ == BLAKE3_OUT_LEN);

std::string Blake3Calculator::Run(std::string_view bytes) {
  blake3_hasher hasher;
  blake3_hasher_init(&hasher);
  blake3_hasher_update(&hasher, bytes.data(), bytes.size());
  std::array<unsigned char, kDigestBytes_> digest = {};
  blake3_hasher_finalize(&hasher, digest.data(), digest.size());
  return Hex(digest);
}

std::string Blake3Calculator::Run(std::istream& stream) {
  blake3_hasher hasher;
  blake3_hasher_init(&hasher);
  std::vector<char> chunk(kChunkBytes_);
  while (stream) {
    stream.read(chunk.data(), static_cast<std::streamsize>(chunk.size()));
    const std::streamsize count = stream.gcount();
    if (count > 0) {
      blake3_hasher_update(&hasher, chunk.data(), static_cast<std::size_t>(count));
    }
  }
  if (stream.bad() || !stream.eof()) {
    throw std::runtime_error("Could not read the data to fingerprint.");
  }
  std::array<unsigned char, kDigestBytes_> digest = {};
  blake3_hasher_finalize(&hasher, digest.data(), digest.size());
  return Hex(digest);
}

std::string Blake3Calculator::Hex(const std::array<unsigned char, kDigestBytes_>& digest) {
  std::string hex;
  hex.reserve(digest.size() * 2);
  for (const unsigned char byte : digest) {
    hex.push_back(kHexDigits_[byte >> kHexDigitBits_]);
    hex.push_back(kHexDigits_[byte & kHexDigitMask_]);
  }
  return hex;
}

}  // namespace phase::common
