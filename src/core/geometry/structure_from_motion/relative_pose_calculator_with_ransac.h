#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_RELATIVE_POSE_CALCULATOR_WITH_RANSAC_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_RELATIVE_POSE_CALCULATOR_WITH_RANSAC_H_

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "core/geometry/structure_from_motion/essential_matrix_calculator_with_five_points.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class RelativePose {
 public:
  const Eigen::Matrix3d& rotation_second_from_first() const;
  void set_rotation_second_from_first(const Eigen::Matrix3d& rotation_second_from_first);
  const Eigen::Vector3d& translation_second_from_first() const;
  void set_translation_second_from_first(const Eigen::Vector3d& translation_second_from_first);
  const std::vector<std::uint8_t>& is_inlier() const;
  std::vector<std::uint8_t>& is_inlier();
  void set_is_inlier(const std::vector<std::uint8_t>& is_inlier);
  std::size_t inlier_count() const;
  void set_inlier_count(std::size_t inlier_count);

 private:
  Eigen::Matrix3d rotation_second_from_first_ = Eigen::Matrix3d::Identity();
  Eigen::Vector3d translation_second_from_first_ = Eigen::Vector3d::Zero();
  std::vector<std::uint8_t> is_inlier_;
  std::size_t inlier_count_ = 0;
};

class RelativePoseCalculatorWithRansac {
 public:
  using Points = Eigen::Matrix<double, Eigen::Dynamic, 2>;

  static std::optional<RelativePose> Run(const Points& first_points, const Points& second_points,
                                         std::uint32_t seed);

  static constexpr double kMaxSampsonDistance_ = 1e-3;

 private:
  static constexpr Eigen::Index kSampleSize_ =
      EssentialMatrixCalculatorWithFivePoints::kPointCount_;
  static constexpr Eigen::Index kRefinementParameterCount_ = 5;
  static constexpr std::size_t kMinIterationCount_ = 32;
  static constexpr std::size_t kMaxIterationCount_ = 1000;
  static constexpr std::size_t kRefinementIterationCount_ = 4;
  static constexpr double kNumericStep_ = 1e-6;
  static constexpr double kMinNormalSquaredNorm_ = 1e-18;

  struct Motion {
    Eigen::Matrix3d rotation = Eigen::Matrix3d::Identity();
    Eigen::Vector3d translation = Eigen::Vector3d::UnitX();
  };

  struct Hypothesis {
    Eigen::Matrix3d essential = Eigen::Matrix3d::Zero();
    double score = 0.0;
    std::size_t inlier_count = 0;
  };

  using RefinementStep = Eigen::Matrix<double, kRefinementParameterCount_, 1>;

  static Hypothesis FindBestHypothesis(const Points& first_points, const Points& second_points,
                                       std::uint32_t seed);
  static Hypothesis Score(const Eigen::Matrix3d& essential, const Points& first_points,
                          const Points& second_points);
  static std::vector<std::uint8_t> CalculateInlierMask(const Eigen::Matrix3d& essential,
                                                       const Points& first_points,
                                                       const Points& second_points);
  static double CalculateSquaredSampsonDistance(const Eigen::Matrix3d& essential,
                                                const Points& first_points,
                                                const Points& second_points, Eigen::Index point);
  static std::optional<Motion> Decompose(const Eigen::Matrix3d& essential,
                                         const Points& first_points, const Points& second_points,
                                         const std::vector<std::uint8_t>& is_inlier);
  static std::size_t CountPointsInFront(const Motion& motion, const Points& first_points,
                                        const Points& second_points,
                                        const std::vector<std::uint8_t>& is_inlier);
  static Motion Refine(const Motion& motion, const Points& first_points,
                       const Points& second_points, const std::vector<std::uint8_t>& is_inlier);
  static Eigen::VectorXd CalculateSampsonResiduals(const Motion& motion, const Points& first_points,
                                                   const Points& second_points,
                                                   const std::vector<std::uint8_t>& is_inlier);
  static Motion Perturb(const Motion& motion, const RefinementStep& step);
  static std::vector<std::uint8_t> SelectInliersInFront(const Motion& motion,
                                                        const Points& first_points,
                                                        const Points& second_points,
                                                        const std::vector<std::uint8_t>& is_inlier);
  static bool IsInFront(const Motion& motion, const Points& first_points,
                        const Points& second_points, Eigen::Index point);
  static Eigen::Matrix3d CalculateEssential(const Motion& motion);
  static Eigen::Matrix3d CalculateCrossMatrix(const Eigen::Vector3d& vector);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_RELATIVE_POSE_CALCULATOR_WITH_RANSAC_H_
