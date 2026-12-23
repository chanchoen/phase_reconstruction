#include "infrastructure/splat/preparation/splat_sort_buffers.h"

#include <gtest/gtest.h>

namespace phase::infrastructure::splat {

TEST(SplatSortBuffersTest, KeepsTheValuesItIsGiven) {
  SplatSortBuffers value;
  value.set_page_capacity(7);
  EXPECT_EQ(value.page_capacity(), 7u);
}

}  // namespace phase::infrastructure::splat
