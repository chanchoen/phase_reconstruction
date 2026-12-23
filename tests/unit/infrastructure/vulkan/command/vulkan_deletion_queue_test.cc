#include "infrastructure/vulkan/command/vulkan_deletion_queue.h"

#include <gtest/gtest.h>

#include <utility>

namespace phase::infrastructure::vulkan {

class CountedRelease {
 public:
  explicit CountedRelease(int* count) : count_(count) {}
  CountedRelease(CountedRelease&& other) noexcept : count_(std::exchange(other.count_, nullptr)) {}
  CountedRelease& operator=(CountedRelease&&) = delete;
  ~CountedRelease() {
    if (count_ != nullptr) {
      ++*count_;
    }
  }

 private:
  int* count_;
};

TEST(VulkanDeletionQueueTest, ReleasesEachResourceOnceItsValueCompletes) {
  int released = 0;
  VulkanDeletionQueue queue;
  queue.Defer(CountedRelease(&released), 3);
  queue.Defer(CountedRelease(&released), 5);
  EXPECT_EQ(queue.pending_count(), 2u);
  EXPECT_EQ(queue.Collect(2), 0u);
  EXPECT_EQ(released, 0);
  EXPECT_EQ(queue.Collect(3), 1u);
  EXPECT_EQ(released, 1);
  EXPECT_EQ(queue.Collect(10), 1u);
  EXPECT_EQ(released, 2);
  EXPECT_EQ(queue.pending_count(), 0u);
}

TEST(VulkanDeletionQueueTest, ReleaseAllEmptiesTheQueue) {
  int released = 0;
  VulkanDeletionQueue queue;
  queue.Defer(CountedRelease(&released), 100);
  queue.ReleaseAll();
  EXPECT_EQ(released, 1);
  EXPECT_EQ(queue.pending_count(), 0u);
}

}  // namespace phase::infrastructure::vulkan
