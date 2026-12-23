#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_MAX_LONG_SIDE_ADVISOR_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_MAX_LONG_SIDE_ADVISOR_H_

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/ports/reconstruction/splat_training_rasterizer.h"
#include "domain/frame/sparse_model.h"

namespace phase::core::module {

class MaxLongSideAdvice {
 public:
  bool fits() const;
  void set_fits(bool fits);
  std::size_t view_count() const;
  void set_view_count(std::size_t view_count);
  int max_long_side() const;
  void set_max_long_side(int max_long_side);
  std::size_t gaussian_count() const;
  void set_gaussian_count(std::size_t gaussian_count);
  long long required_mebibytes() const;
  void set_required_mebibytes(long long required_mebibytes);
  long long budget_mebibytes() const;
  void set_budget_mebibytes(long long budget_mebibytes);
  int suggested_max_long_side() const;
  void set_suggested_max_long_side(int suggested_max_long_side);

 private:
  bool fits_ = true;
  std::size_t view_count_ = 0;
  int max_long_side_ = 0;
  std::size_t gaussian_count_ = 0;
  long long required_mebibytes_ = 0;
  long long budget_mebibytes_ = 0;
  int suggested_max_long_side_ = 0;
};

class MaxLongSideAdvisor {
 public:
  static std::optional<MaxLongSideAdvice> Run(const domain::frame::SparseModel& model,
                                              int max_long_side,
                                              const cache::ViewImageCache* view_image_cache,
                                              const ports::SplatTrainingRasterizer* rasterizer);

 private:
  static std::vector<std::pair<int, int>> SourceSizes(const domain::frame::SparseModel& model);

  static constexpr double kMebibyte_ = 1024.0 * 1024.0;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_MAX_LONG_SIDE_ADVISOR_H_
