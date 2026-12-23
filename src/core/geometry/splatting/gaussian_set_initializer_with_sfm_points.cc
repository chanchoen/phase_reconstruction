#include "core/geometry/splatting/gaussian_set_initializer_with_sfm_points.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <numeric>
#include <utility>

#include "core/geometry/accelerator/nearest_neighbor_distance_calculator_with_kd_tree.h"
#include "core/geometry/splatting/spherical_harmonics_basis_calculator.h"
#include "core/geometry/transform/opacity_logit_converter.h"
#include "domain/frame/rgb_image.h"

namespace phase::core::geometry {

const PercentileRank GaussianSetInitializerWithSfmPoints::kErrorRank_ =
    GaussianSetInitializerWithSfmPoints::CreateRank(PercentileRounding::kFloor,
                                                    PercentilePrecision::kDouble);

int SfmPointInitializationOptions::sh_degree() const {
  return sh_degree_;
}

void SfmPointInitializationOptions::set_sh_degree(int sh_degree) {
  sh_degree_ = sh_degree;
}

float SfmPointInitializationOptions::initial_opacity() const {
  return initial_opacity_;
}

void SfmPointInitializationOptions::set_initial_opacity(float initial_opacity) {
  initial_opacity_ = initial_opacity;
}

int SfmPointInitializationOptions::neighbor_count() const {
  return neighbor_count_;
}

void SfmPointInitializationOptions::set_neighbor_count(int neighbor_count) {
  neighbor_count_ = neighbor_count;
}

float SfmPointInitializationOptions::min_scale() const {
  return min_scale_;
}

void SfmPointInitializationOptions::set_min_scale(float min_scale) {
  min_scale_ = min_scale;
}

float SfmPointInitializationOptions::max_scale() const {
  return max_scale_;
}

void SfmPointInitializationOptions::set_max_scale(float max_scale) {
  max_scale_ = max_scale;
}

float SfmPointInitializationOptions::isolated_point_scale() const {
  return isolated_point_scale_;
}

void SfmPointInitializationOptions::set_isolated_point_scale(float isolated_point_scale) {
  isolated_point_scale_ = isolated_point_scale;
}

Eigen::Index SfmPointInitializationOptions::max_point_count() const {
  return max_point_count_;
}

void SfmPointInitializationOptions::set_max_point_count(Eigen::Index max_point_count) {
  max_point_count_ = max_point_count;
}

std::uint32_t SfmPointInitializationOptions::subsampling_seed() const {
  return subsampling_seed_;
}

void SfmPointInitializationOptions::set_subsampling_seed(std::uint32_t subsampling_seed) {
  subsampling_seed_ = subsampling_seed;
}

bool SfmPointInitializationOptions::filter_by_reprojection_error() const {
  return filter_by_reprojection_error_;
}

void SfmPointInitializationOptions::set_filter_by_reprojection_error(
    bool filter_by_reprojection_error) {
  filter_by_reprojection_error_ = filter_by_reprojection_error;
}

float SfmPointInitializationOptions::reprojection_error_quantile() const {
  return reprojection_error_quantile_;
}

void SfmPointInitializationOptions::set_reprojection_error_quantile(
    float reprojection_error_quantile) {
  reprojection_error_quantile_ = reprojection_error_quantile;
}

const std::shared_ptr<domain::splat::GaussianSet>& SfmPointInitialization::gaussians() const {
  return gaussians_;
}

void SfmPointInitialization::set_gaussians(std::shared_ptr<domain::splat::GaussianSet> gaussians) {
  gaussians_ = std::move(gaussians);
}

SfmPointInitializationFailure SfmPointInitialization::failure() const {
  return failure_;
}

void SfmPointInitialization::set_failure(SfmPointInitializationFailure failure) {
  failure_ = failure;
}

SfmPointInitialization GaussianSetInitializerWithSfmPoints::Run(
    const Eigen::MatrixXf& points, const Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>& colors,
    const Eigen::VectorXf& reprojection_errors, const SfmPointInitializationOptions& options) {
  const SfmPointInitializationFailure input_failure =
      InputFailure(points, colors, reprojection_errors, options);
  if (input_failure != SfmPointInitializationFailure::kNone) {
    return Failure(input_failure);
  }

  std::vector<Eigen::Index> kept;
  if (options.filter_by_reprojection_error() && points.rows() > 0) {
    kept = FilterByReprojectionError(reprojection_errors, options.reprojection_error_quantile());
  } else {
    kept.resize(static_cast<std::size_t>(points.rows()));
    std::iota(kept.begin(), kept.end(), Eigen::Index{0});
  }
  if (options.max_point_count() > 0 &&
      !Subsample(options.max_point_count(), options.subsampling_seed(), &kept)) {
    return Failure(SfmPointInitializationFailure::kTooManyPointsToSubsample);
  }

  const Eigen::Index count = static_cast<Eigen::Index>(kept.size());
  const Eigen::Index sh_columns = 3 * (options.sh_degree() + 1) * (options.sh_degree() + 1);
  SfmPointInitialization result;
  result.set_gaussians(std::make_shared<domain::splat::GaussianSet>());
  domain::splat::GaussianSet& gaussians = *result.gaussians();
  gaussians.set_sh_degree(options.sh_degree());
  gaussians.positions().resize(count, 3);
  gaussians.log_scales().resize(count, 3);
  gaussians.rotations().resize(count, domain::splat::GaussianSet::kRotationColumnCount_);
  gaussians.logit_opacities().resize(count);
  gaussians.sh_coefficients() = Eigen::MatrixXf::Zero(count, sh_columns);
  Eigen::MatrixXf& positions = gaussians.positions();
  for (Eigen::Index row = 0; row < count; ++row) {
    positions.row(row) = points.row(kept[static_cast<std::size_t>(row)]);
  }
  if (count == 0) {
    return result;
  }

  const double opacity = static_cast<double>(options.initial_opacity());
  gaussians.logit_opacities().setConstant(
      static_cast<float>(OpacityLogitConverter::ToLogit(opacity)));
  gaussians.rotations().setZero();
  gaussians.rotations().col(0).setOnes();

  const std::shared_ptr<Eigen::MatrixXf> nearest_distances =
      NearestNeighborDistanceCalculatorWithKdTree::Run(gaussians.positions(),
                                                       options.neighbor_count());
  if (nearest_distances == nullptr) {
    return Failure(SfmPointInitializationFailure::kTooManyPointsForNeighborSearch);
  }
  const Eigen::MatrixXf& neighbor_distances = *nearest_distances;
  const double min_scale = static_cast<double>(options.min_scale());
  const double max_scale = static_cast<double>(options.max_scale());
  const double isolated_point_scale = static_cast<double>(options.isolated_point_scale());
  Eigen::MatrixXf& log_scales = gaussians.log_scales();
  Eigen::MatrixXf& sh_coefficients = gaussians.sh_coefficients();
  for (Eigen::Index row = 0; row < count; ++row) {
    double scale = isolated_point_scale;
    if (neighbor_distances.cols() > 0) {
      scale = neighbor_distances.row(row).cast<double>().mean();
    }
    const float log_scale = static_cast<float>(std::log(std::clamp(scale, min_scale, max_scale)));
    log_scales.row(row).setConstant(log_scale);

    const Eigen::Index source = kept[static_cast<std::size_t>(row)];
    for (int channel = 0; channel < 3; ++channel) {
      const double unit_color = static_cast<double>(colors(source, channel)) /
                                static_cast<double>(domain::frame::RgbImage::kMaxCodeValue_);
      sh_coefficients(row, channel) = static_cast<float>(
          (unit_color - 0.5) / SphericalHarmonicsBasisCalculator::kDegreeZeroBasis_);
    }
  }
  return result;
}

SfmPointInitializationFailure GaussianSetInitializerWithSfmPoints::InputFailure(
    const Eigen::MatrixXf& points, const Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>& colors,
    const Eigen::VectorXf& reprojection_errors, const SfmPointInitializationOptions& options) {
  if (options.sh_degree() < 0 || options.sh_degree() > 3) {
    return SfmPointInitializationFailure::kShDegree;
  }
  if (!(options.initial_opacity() > 0.0f && options.initial_opacity() < 1.0f)) {
    return SfmPointInitializationFailure::kInitialOpacity;
  }
  if (options.neighbor_count() < 1) {
    return SfmPointInitializationFailure::kNeighborCount;
  }
  if (!(options.min_scale() > 0.0f) || !std::isfinite(options.min_scale()) ||
      !(options.max_scale() >= options.min_scale()) || !(options.isolated_point_scale() > 0.0f) ||
      !std::isfinite(options.isolated_point_scale())) {
    return SfmPointInitializationFailure::kScales;
  }
  if (options.max_point_count() < 0) {
    return SfmPointInitializationFailure::kNegativeMaxPointCount;
  }
  if (options.max_point_count() >
      static_cast<Eigen::Index>(std::numeric_limits<std::uint32_t>::max())) {
    return SfmPointInitializationFailure::kMaxPointCountTooLarge;
  }
  if (!(points.cols() == 3 || (points.rows() == 0 && points.cols() == 0))) {
    return SfmPointInitializationFailure::kPointShape;
  }
  if (colors.rows() != points.rows()) {
    return SfmPointInitializationFailure::kColorRows;
  }
  if (!points.allFinite()) {
    return SfmPointInitializationFailure::kNonFinitePoints;
  }
  if (reprojection_errors.size() != 0 && reprojection_errors.size() != points.rows()) {
    return SfmPointInitializationFailure::kReprojectionErrorRows;
  }
  if (options.filter_by_reprojection_error()) {
    if (!(options.reprojection_error_quantile() > 0.0f &&
          options.reprojection_error_quantile() <= 1.0f)) {
      return SfmPointInitializationFailure::kReprojectionErrorQuantile;
    }
    if (reprojection_errors.size() != points.rows() || !reprojection_errors.allFinite()) {
      return SfmPointInitializationFailure::kFilterErrors;
    }
  }
  return SfmPointInitializationFailure::kNone;
}

SfmPointInitialization GaussianSetInitializerWithSfmPoints::Failure(
    SfmPointInitializationFailure failure) {
  SfmPointInitialization result;
  result.set_failure(failure);
  return result;
}

std::vector<Eigen::Index> GaussianSetInitializerWithSfmPoints::FilterByReprojectionError(
    const Eigen::VectorXf& reprojection_errors, float quantile) {
  std::vector<float> errors(reprojection_errors.data(),
                            reprojection_errors.data() + reprojection_errors.size());
  const float threshold = PercentileCalculator::Run(&errors, quantile, kErrorRank_);

  std::vector<Eigen::Index> kept;
  for (Eigen::Index row = 0; row < reprojection_errors.size(); ++row) {
    if (reprojection_errors(row) <= threshold) {
      kept.push_back(row);
    }
  }
  return kept;
}

bool GaussianSetInitializerWithSfmPoints::Subsample(Eigen::Index max_count, std::uint32_t seed,
                                                    std::vector<Eigen::Index>* indices) {
  const std::size_t target = static_cast<std::size_t>(max_count);
  if (indices->size() <= target) {
    return true;
  }
  if (indices->size() > std::size_t{std::numeric_limits<std::uint32_t>::max()}) {
    return false;
  }
  std::mt19937 engine(seed);
  for (std::size_t slot = 0; slot < target; ++slot) {
    const std::uint32_t remaining = static_cast<std::uint32_t>(indices->size() - slot);
    const std::size_t pick = slot + SampleBelow(remaining, &engine);
    std::swap((*indices)[slot], (*indices)[pick]);
  }
  indices->resize(target);
  std::sort(indices->begin(), indices->end());
  return true;
}

std::uint32_t GaussianSetInitializerWithSfmPoints::SampleBelow(std::uint32_t bound,
                                                               std::mt19937* engine) {
  const std::uint32_t threshold = static_cast<std::uint32_t>(0u - bound) % bound;
  for (;;) {
    const std::uint32_t value = static_cast<std::uint32_t>((*engine)());
    if (value >= threshold) {
      return value % bound;
    }
  }
}

PercentileRank GaussianSetInitializerWithSfmPoints::CreateRank(PercentileRounding rounding,
                                                               PercentilePrecision precision) {
  PercentileRank rank;
  rank.set_rounding(rounding);
  rank.set_precision(precision);
  return rank;
}

}  // namespace phase::core::geometry
