#include "test_support/cpu_reference/splat_pixel_list_calculator.h"

#include <algorithm>
#include <cstddef>
#include <numeric>

namespace phase::core::geometry {

SplatPixelLists SplatPixelListCalculator::Run(
    const std::vector<domain::splat::ProjectedSplat>& projected, int width, int height) {
  SplatPixelLists lists;
  lists.depth_sorted = SortByDepth(projected);
  const std::vector<int> counts = CountPerPixel(projected, lists.depth_sorted, width, height);
  lists.offsets.assign(counts.size() + 1, 0);
  std::partial_sum(counts.begin(), counts.end(), lists.offsets.begin() + 1);
  FillLists(projected, width, &lists);
  return lists;
}

std::vector<int> SplatPixelListCalculator::SortByDepth(
    const std::vector<domain::splat::ProjectedSplat>& projected) {
  std::vector<int> order;
  for (std::size_t index = 0; index < projected.size(); ++index) {
    if (projected[index].is_visible()) {
      order.push_back(static_cast<int>(index));
    }
  }
  std::sort(order.begin(), order.end(), [&projected](int left, int right) {
    const float left_depth = projected[static_cast<std::size_t>(left)].depth();
    const float right_depth = projected[static_cast<std::size_t>(right)].depth();
    return left_depth < right_depth || (left_depth == right_depth && left < right);
  });
  return order;
}

std::vector<int> SplatPixelListCalculator::CountPerPixel(
    const std::vector<domain::splat::ProjectedSplat>& projected,
    const std::vector<int>& depth_sorted, int width, int height) {
  std::vector<int> counts(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), 0);
  for (const int splat_index : depth_sorted) {
    const domain::splat::GaussianScreenExtent& extent =
        projected[static_cast<std::size_t>(splat_index)].extent();
    const Eigen::Vector2i& pixel_min = extent.pixel_min();
    const Eigen::Vector2i& pixel_max = extent.pixel_max();
    for (int y = pixel_min.y(); y < pixel_max.y(); ++y) {
      for (int x = pixel_min.x(); x < pixel_max.x(); ++x) {
        ++counts[static_cast<std::size_t>(y) * width + x];
      }
    }
  }
  return counts;
}

void SplatPixelListCalculator::FillLists(
    const std::vector<domain::splat::ProjectedSplat>& projected, int width,
    SplatPixelLists* lists) {
  lists->splats.assign(static_cast<std::size_t>(lists->offsets.back()), -1);
  std::vector<int> cursor(lists->offsets.begin(), lists->offsets.end() - 1);
  for (const int splat_index : lists->depth_sorted) {
    const domain::splat::GaussianScreenExtent& extent =
        projected[static_cast<std::size_t>(splat_index)].extent();
    const Eigen::Vector2i& pixel_min = extent.pixel_min();
    const Eigen::Vector2i& pixel_max = extent.pixel_max();
    for (int y = pixel_min.y(); y < pixel_max.y(); ++y) {
      for (int x = pixel_min.x(); x < pixel_max.x(); ++x) {
        int& slot = cursor[static_cast<std::size_t>(y) * width + x];
        lists->splats[static_cast<std::size_t>(slot)] = splat_index;
        ++slot;
      }
    }
  }
}

}  // namespace phase::core::geometry
