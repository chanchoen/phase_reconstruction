#include "common/blake3_calculator.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <sstream>
#include <string>

namespace phase::common {

static std::string RepeatingBytes(std::size_t length) {
  std::string bytes(length, '\0');
  for (std::size_t index = 0; index < length; ++index) {
    bytes[index] = static_cast<char>(index % 251);
  }
  return bytes;
}

TEST(Blake3Calculator, MatchesTheOfficialTestVectors) {
  EXPECT_EQ(Blake3Calculator::Run(""),
            "af1349b9f5f9a1a6a0404dea36dcc9499bcb25c9adc112b7cc9a93cae41f3262");
  EXPECT_EQ(Blake3Calculator::Run("abc"),
            "6437b3ac38465133ffb63b75273a8db548c558465d79db03fd359c6cd5bd9d85");
  EXPECT_EQ(Blake3Calculator::Run(RepeatingBytes(1)),
            "2d3adedff11b61f14c886e35afa036736dcd87a74d27b5c1510225d0f592e213");
  EXPECT_EQ(Blake3Calculator::Run(RepeatingBytes(1024)),
            "42214739f095a406f3fc83deb889744ac00df831c10daa55189b5d121c855af7");
  EXPECT_EQ(Blake3Calculator::Run(RepeatingBytes(1025)),
            "d00278ae47eb27b34faecf67b4fe263f82d5412916c1ffd97c8cb7fb814b8444");
  EXPECT_EQ(Blake3Calculator::Run(RepeatingBytes(102400)),
            "bc3e3d41a1146b069abffad3c0d44860cf664390afce4d9661f7902e7943e085");
}

TEST(Blake3Calculator, HashesAStreamLikeTheSameBytes) {
  const std::string bytes = RepeatingBytes(200000);
  std::istringstream stream(bytes);
  EXPECT_EQ(Blake3Calculator::Run(stream), Blake3Calculator::Run(bytes));
}

}  // namespace phase::common
