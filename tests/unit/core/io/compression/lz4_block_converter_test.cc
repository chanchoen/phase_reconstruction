#include "core/io/compression/lz4_block_converter.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <optional>
#include <vector>

#include "test_support/trajectory_test_support.h"

namespace phase::core::io {

using Bytes = std::vector<std::uint8_t>;

static std::optional<Bytes> Decode(const Bytes& block, std::size_t max = 1 << 20) {
  return Lz4BlockConverter::Run(std::span<const std::uint8_t>(block), max);
}

TEST(Lz4BlockConverter, DecodesLiteralOnlyBlocksOfAnyLength) {
  for (const auto& length : {std::size_t{0}, std::size_t{1}, std::size_t{14}, std::size_t{15},
                             std::size_t{269}, std::size_t{270}, std::size_t{1000}}) {
    Bytes bytes(length);
    for (std::size_t index = 0; index < length; ++index) {
      bytes[index] = static_cast<std::uint8_t>(index * 7 + 3);
    }
    const std::optional<Bytes> decoded = Decode(test_support::LiteralLz4Block(bytes));
    ASSERT_TRUE(decoded.has_value()) << length;
    EXPECT_EQ(*decoded, bytes) << length;
  }
}

TEST(Lz4BlockConverter, CopiesOverlappingMatchesAndLongMatchLengths) {
  const Bytes block = {0x2F, 'a', 'b', 0x02, 0x00, 0x03, 0x50, 'V', 'W', 'X', 'Y', 'Z'};
  const std::optional<Bytes> decoded = Decode(block);
  ASSERT_TRUE(decoded.has_value());
  Bytes expected = {'a', 'b'};
  for (int index = 0; index < 22; ++index) {
    expected.push_back(index % 2 == 0 ? 'a' : 'b');
  }
  expected.insert(expected.end(), {'V', 'W', 'X', 'Y', 'Z'});
  EXPECT_EQ(*decoded, expected);
  const std::optional<Bytes> run = Decode({0x11, 'x', 0x01, 0x00, 0x50, 'y', 'y', 'y', 'y', 'y'});
  ASSERT_TRUE(run.has_value());
  Bytes expected_run(6, 'x');
  expected_run.insert(expected_run.end(), 5, 'y');
  EXPECT_EQ(*run, expected_run);
}

TEST(Lz4BlockConverter, RejectsCorruptBlocks) {
  EXPECT_FALSE(Decode({0x30, 'a', 'b'}).has_value());
  EXPECT_FALSE(Decode({0x10, 'a', 0x00, 0x00}).has_value());
  EXPECT_FALSE(Decode({0x10, 'a', 0x02, 0x00}).has_value());
  EXPECT_FALSE(Decode({0x10, 'a', 0x01}).has_value());
  EXPECT_FALSE(Decode({0xF0, 0xFF}).has_value());
  EXPECT_FALSE(Decode({0x1F, 'a', 0x01, 0x00, 0xFF}).has_value());
  EXPECT_FALSE(Decode({0x11, 'x', 0x01, 0x00, 0x00}).has_value());
  EXPECT_FALSE(Decode({0x11, 'x', 0x01, 0x00, 0x50, 'y', 'y', 'y', 'y', 'y'}, 10).has_value());
}

}  // namespace phase::core::io
