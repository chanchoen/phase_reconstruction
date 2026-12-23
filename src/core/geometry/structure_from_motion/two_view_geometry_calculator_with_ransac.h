#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_TWO_VIEW_GEOMETRY_CALCULATOR_WITH_RANSAC_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_TWO_VIEW_GEOMETRY_CALCULATOR_WITH_RANSAC_H_

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <vector>

#include "core/geometry/structure_from_motion/fundamental_matrix_calculator_with_eight_points.h"
#include "core/geometry/structure_from_motion/fundamental_matrix_calculator_with_seven_points.h"
#include "core/geometry/structure_from_motion/homography_calculator_with_direct_linear_transform.h"
#include "domain/sfm/view_graph.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class TwoViewGeometry {
 public:
  domain::sfm::TwoViewConfiguration configuration() const;
  void set_configuration(domain::sfm::TwoViewConfiguration configuration);
  const Eigen::Matrix3d& fundamental() const;
  void set_fundamental(const Eigen::Matrix3d& fundamental);
  const Eigen::Matrix3d& homography() const;
  void set_homography(const Eigen::Matrix3d& homography);
  const std::vector<std::uint8_t>& is_inlier() const;
  std::vector<std::uint8_t>& is_inlier();
  void set_is_inlier(const std::vector<std::uint8_t>& is_inlier);
  std::size_t inlier_count() const;
  void set_inlier_count(std::size_t inlier_count);

 private:
  domain::sfm::TwoViewConfiguration configuration_ = domain::sfm::TwoViewConfiguration::kDegenerate;
  Eigen::Matrix3d fundamental_ = Eigen::Matrix3d::Zero();
  Eigen::Matrix3d homography_ = Eigen::Matrix3d::Zero();
  std::vector<std::uint8_t> is_inlier_;
  std::size_t inlier_count_ = 0;
};

class TwoViewGeometryCalculatorWithRansac {
 public:
  using Points = Eigen::Matrix<double, Eigen::Dynamic, 2>;

  static TwoViewGeometry Run(const Points& first_points, const Points& second_points,
                             std::uint32_t seed);

  static constexpr std::size_t kMinInlierCount_ = 15;
  static constexpr double kMaxErrorPixels_ = 4.0;
  static constexpr double kMaxHomographyInlierRatio_ = 0.8;

 private:
  struct Model {
    Eigen::Matrix3d matrix = Eigen::Matrix3d::Zero();
    double cost = std::numeric_limits<double>::infinity();
    std::size_t inlier_count = 0;
  };

  struct FundamentalEstimator {
    static constexpr Eigen::Index kSampleSize_ =
        FundamentalMatrixCalculatorWithSevenPoints::kPointCount_;
    static constexpr Eigen::Index kRefitSize_ =
        FundamentalMatrixCalculatorWithEightPoints::kMinPointCount_;
    static std::vector<Eigen::Matrix3d> Solve(const Points& first_sample,
                                              const Points& second_sample);
    static std::optional<Eigen::Matrix3d> Refit(const Points& first_points,
                                                const Points& second_points);
    static double CalculateSquaredError(const Eigen::Matrix3d& fundamental,
                                        const Points& first_points, const Points& second_points,
                                        Eigen::Index point);
  };

  struct HomographyEstimator {
    static constexpr Eigen::Index kSampleSize_ =
        HomographyCalculatorWithDirectLinearTransform::kMinPointCount_;
    static constexpr Eigen::Index kRefitSize_ =
        HomographyCalculatorWithDirectLinearTransform::kMinPointCount_;
    static std::vector<Eigen::Matrix3d> Solve(const Points& first_sample,
                                              const Points& second_sample);
    static std::optional<Eigen::Matrix3d> Refit(const Points& first_points,
                                                const Points& second_points);
    static double CalculateSquaredError(const Eigen::Matrix3d& homography,
                                        const Points& first_points, const Points& second_points,
                                        Eigen::Index point);
  };

  template <typename Estimator>
  static Model FindBestModel(const Points& first_points, const Points& second_points,
                             double min_inlier_ratio, std::uint32_t seed);
  template <typename Estimator>
  static Model Score(const Eigen::Matrix3d& matrix, const Points& first_points,
                     const Points& second_points, double max_cost);
  template <typename Estimator>
  static Model RefineLocally(const Model& model, const Points& first_points,
                             const Points& second_points);
  template <typename Estimator>
  static std::vector<std::uint8_t> CalculateInlierMask(const Eigen::Matrix3d& matrix,
                                                       const Points& first_points,
                                                       const Points& second_points);
  static Points SelectRows(const Points& points, const std::vector<std::uint8_t>& is_selected,
                           std::size_t selected_count);

  static constexpr std::size_t kMinTrialCount_ = 100;
  static constexpr std::size_t kMaxTrialCount_ = 10000;
  static constexpr double kMinInlierRatio_ = 0.25;
  static constexpr std::size_t kLocalRefinementCount_ = 3;
  static constexpr double kMinHomogeneousScale_ = 1e-18;
  static constexpr std::uint32_t kHomographySeedOffset_ = 0x9e3779b9u;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_TWO_VIEW_GEOMETRY_CALCULATOR_WITH_RANSAC_H_
