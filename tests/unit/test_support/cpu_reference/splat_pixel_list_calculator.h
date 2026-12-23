#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_PIXEL_LIST_CALCULATOR_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_PIXEL_LIST_CALCULATOR_H_

#include <vector>

#include "domain/splat/projected_splat.h"

namespace phase::core::geometry {

struct SplatPixelLists {
  std::vector<int> depth_sorted;
  std::vector<int> offsets;
  std::vector<int> splats;
};

class SplatPixelListCalculator {
 public:
  static SplatPixelLists Run(const std::vector<domain::splat::ProjectedSplat>& projected, int width,
                             int height);

 private:
  static std::vector<int> SortByDepth(const std::vector<domain::splat::ProjectedSplat>& projected);
  static std::vector<int> CountPerPixel(const std::vector<domain::splat::ProjectedSplat>& projected,
                                        const std::vector<int>& depth_sorted, int width,
                                        int height);
  static void FillLists(const std::vector<domain::splat::ProjectedSplat>& projected, int width,
                        SplatPixelLists* lists);
};

}  // namespace phase::core::geometry

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_PIXEL_LIST_CALCULATOR_H_
