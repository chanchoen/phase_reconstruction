#ifndef CORE_GEOMETRY_SPLATTING_GAUSSIAN_RAY_INDEX_GENERATOR_H_
#define CORE_GEOMETRY_SPLATTING_GAUSSIAN_RAY_INDEX_GENERATOR_H_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"
#include "wrapped_external/spatial_hash_include.h"

#include "domain/splat/gaussian_set.h"

namespace phase::core::geometry {

class GaussianRayIndex {
 public:
  using CellMap = spatial_hash::IndexHashMap<std::vector<std::uint32_t>>;

  bool IsEmpty() const;
  const Eigen::MatrixXf& means() const;
  Eigen::MatrixXf& means();
  const Eigen::MatrixXf& inverse_covariances() const;
  Eigen::MatrixXf& inverse_covariances();
  const Eigen::VectorXf& opacities() const;
  Eigen::VectorXf& opacities();
  const std::vector<float>& cell_sizes() const;
  std::vector<float>& cell_sizes();
  const std::vector<CellMap>& levels() const;
  std::vector<CellMap>& levels();
  const Eigen::Vector3f& low() const;
  void set_low(const Eigen::Vector3f& low);
  const Eigen::Vector3f& high() const;
  void set_high(const Eigen::Vector3f& high);

 private:
  Eigen::MatrixXf means_;
  Eigen::MatrixXf inverse_covariances_;
  Eigen::VectorXf opacities_;
  std::vector<float> cell_sizes_;
  std::vector<CellMap> levels_;
  Eigen::Vector3f low_ = Eigen::Vector3f::Zero();
  Eigen::Vector3f high_ = Eigen::Vector3f::Zero();
};

class GaussianRayIndexGenerator {
 public:
  static constexpr float kMinAlpha_ = 1.0f / 255.0f;
  static constexpr float kMaxReachSigmas_ = 3.0f;
  static constexpr float kMinScale_ = 1e-4f;
  static constexpr int kMaxCellsPerAxis_ = 4;
  static constexpr float kLevelGrowth_ = 4.0f;
  static constexpr float kBaseCellReachRatio_ = 2.0f;
  static constexpr int kMaxLevelCount_ = 16;

  static GaussianRayIndex Run(const std::vector<const domain::splat::GaussianSet*>& parts);

 private:
  static constexpr Eigen::Index kRowsPerTask_ = 4096;
  static constexpr int kInverseCovarianceColumnCount_ = 6;

  static std::vector<Eigen::Index> CalculateKeptRows(
      const std::vector<const domain::splat::GaussianSet*>& parts, std::vector<int>* part_of_row);
  static void ApplyRows(const std::vector<const domain::splat::GaussianSet*>& parts,
                        const std::vector<Eigen::Index>& source_rows,
                        const std::vector<int>& part_of_row, GaussianRayIndex* index,
                        Eigen::MatrixXf* half_extents);
  static float CalculateBaseCellSize(const Eigen::MatrixXf& half_extents);
  static void ApplyCells(const Eigen::MatrixXf& half_extents, float base_cell_size,
                         GaussianRayIndex* index);
  static int CalculateLevel(const Eigen::Vector3f& low, const Eigen::Vector3f& high,
                            float base_cell_size);
  static bool FitsCells(const Eigen::Vector3f& low, const Eigen::Vector3f& high, float cell_size);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SPLATTING_GAUSSIAN_RAY_INDEX_GENERATOR_H_
