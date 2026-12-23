#ifndef CORE_GEOMETRY_SPLATTING_GAUSSIAN_SET_INITIALIZER_WITH_SFM_POINTS_H_
#define CORE_GEOMETRY_SPLATTING_GAUSSIAN_SET_INITIALIZER_WITH_SFM_POINTS_H_

#include <cstdint>
#include <limits>
#include <memory>
#include <random>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/statistics/percentile_calculator.h"
#include "domain/splat/gaussian_set.h"

namespace phase::core::geometry {

class SfmPointInitializationOptions {
 public:
  int sh_degree() const;
  void set_sh_degree(int sh_degree);
  float initial_opacity() const;
  void set_initial_opacity(float initial_opacity);
  int neighbor_count() const;
  void set_neighbor_count(int neighbor_count);
  float min_scale() const;
  void set_min_scale(float min_scale);
  float max_scale() const;
  void set_max_scale(float max_scale);
  float isolated_point_scale() const;
  void set_isolated_point_scale(float isolated_point_scale);
  Eigen::Index max_point_count() const;
  void set_max_point_count(Eigen::Index max_point_count);
  std::uint32_t subsampling_seed() const;
  void set_subsampling_seed(std::uint32_t subsampling_seed);
  bool filter_by_reprojection_error() const;
  void set_filter_by_reprojection_error(bool filter_by_reprojection_error);
  float reprojection_error_quantile() const;
  void set_reprojection_error_quantile(float reprojection_error_quantile);

 private:
  int sh_degree_ = 3;
  float initial_opacity_ = 0.1f;
  int neighbor_count_ = 3;
  float min_scale_ = 1e-6f;
  float max_scale_ = std::numeric_limits<float>::infinity();
  float isolated_point_scale_ = 0.01f;
  Eigen::Index max_point_count_ = 0;
  std::uint32_t subsampling_seed_ = 0;
  bool filter_by_reprojection_error_ = false;
  float reprojection_error_quantile_ = 0.95f;
};

enum class SfmPointInitializationFailure {
  kNone,
  kShDegree,
  kInitialOpacity,
  kNeighborCount,
  kScales,
  kNegativeMaxPointCount,
  kMaxPointCountTooLarge,
  kPointShape,
  kColorRows,
  kNonFinitePoints,
  kReprojectionErrorRows,
  kReprojectionErrorQuantile,
  kFilterErrors,
  kTooManyPointsToSubsample,
  kTooManyPointsForNeighborSearch,
};

class SfmPointInitialization {
 public:
  const std::shared_ptr<domain::splat::GaussianSet>& gaussians() const;
  void set_gaussians(std::shared_ptr<domain::splat::GaussianSet> gaussians);
  SfmPointInitializationFailure failure() const;
  void set_failure(SfmPointInitializationFailure failure);

 private:
  std::shared_ptr<domain::splat::GaussianSet> gaussians_;
  SfmPointInitializationFailure failure_ = SfmPointInitializationFailure::kNone;
};

class GaussianSetInitializerWithSfmPoints {
 public:
  static SfmPointInitialization Run(const Eigen::MatrixXf& points,
                                    const Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>& colors,
                                    const Eigen::VectorXf& reprojection_errors,
                                    const SfmPointInitializationOptions& options);

 private:
  static SfmPointInitializationFailure InputFailure(
      const Eigen::MatrixXf& points, const Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>& colors,
      const Eigen::VectorXf& reprojection_errors, const SfmPointInitializationOptions& options);
  static SfmPointInitialization Failure(SfmPointInitializationFailure failure);
  static std::vector<Eigen::Index> FilterByReprojectionError(
      const Eigen::VectorXf& reprojection_errors, float quantile);
  static bool Subsample(Eigen::Index max_count, std::uint32_t seed,
                        std::vector<Eigen::Index>* indices);
  static std::uint32_t SampleBelow(std::uint32_t bound, std::mt19937* engine);
  static PercentileRank CreateRank(PercentileRounding rounding, PercentilePrecision precision);

  static const PercentileRank kErrorRank_;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SPLATTING_GAUSSIAN_SET_INITIALIZER_WITH_SFM_POINTS_H_
