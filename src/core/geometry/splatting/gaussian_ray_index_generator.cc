#include "core/geometry/splatting/gaussian_ray_index_generator.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

#include "wrapped_external/tbb_include.h"

#include "core/geometry/statistics/median_calculator.h"
#include "core/geometry/transform/opacity_logit_converter.h"
#include "core/geometry/transform/rotation_matrix_calculator.h"

namespace phase::core::geometry {

bool GaussianRayIndex::IsEmpty() const {
  return opacities_.size() == 0 || levels_.empty();
}

const Eigen::MatrixXf& GaussianRayIndex::means() const {
  return means_;
}

Eigen::MatrixXf& GaussianRayIndex::means() {
  return means_;
}

const Eigen::MatrixXf& GaussianRayIndex::inverse_covariances() const {
  return inverse_covariances_;
}

Eigen::MatrixXf& GaussianRayIndex::inverse_covariances() {
  return inverse_covariances_;
}

const Eigen::VectorXf& GaussianRayIndex::opacities() const {
  return opacities_;
}

Eigen::VectorXf& GaussianRayIndex::opacities() {
  return opacities_;
}

const std::vector<float>& GaussianRayIndex::cell_sizes() const {
  return cell_sizes_;
}

std::vector<float>& GaussianRayIndex::cell_sizes() {
  return cell_sizes_;
}

const std::vector<GaussianRayIndex::CellMap>& GaussianRayIndex::levels() const {
  return levels_;
}

std::vector<GaussianRayIndex::CellMap>& GaussianRayIndex::levels() {
  return levels_;
}

const Eigen::Vector3f& GaussianRayIndex::low() const {
  return low_;
}

void GaussianRayIndex::set_low(const Eigen::Vector3f& low) {
  low_ = low;
}

const Eigen::Vector3f& GaussianRayIndex::high() const {
  return high_;
}

void GaussianRayIndex::set_high(const Eigen::Vector3f& high) {
  high_ = high;
}

GaussianRayIndex GaussianRayIndexGenerator::Run(
    const std::vector<const domain::splat::GaussianSet*>& parts) {
  GaussianRayIndex index;
  std::vector<int> part_of_row;
  const std::vector<Eigen::Index> source_rows = CalculateKeptRows(parts, &part_of_row);
  if (source_rows.empty()) {
    return index;
  }
  Eigen::MatrixXf half_extents;
  ApplyRows(parts, source_rows, part_of_row, &index, &half_extents);
  const float base_cell_size = CalculateBaseCellSize(half_extents);
  if (!(base_cell_size > 0.0f) || !std::isfinite(base_cell_size)) {
    return GaussianRayIndex();
  }
  ApplyCells(half_extents, base_cell_size, &index);
  return index;
}

std::vector<Eigen::Index> GaussianRayIndexGenerator::CalculateKeptRows(
    const std::vector<const domain::splat::GaussianSet*>& parts, std::vector<int>* part_of_row) {
  std::vector<Eigen::Index> rows;
  for (std::size_t part = 0; part < parts.size(); ++part) {
    if (parts[part] == nullptr) {
      continue;
    }
    const Eigen::VectorXf& logits = parts[part]->logit_opacities();
    for (Eigen::Index row = 0; row < parts[part]->size(); ++row) {
      if (OpacityLogitConverter::ToOpacity(logits(row)) >= kMinAlpha_) {
        rows.push_back(row);
        part_of_row->push_back(static_cast<int>(part));
      }
    }
  }
  return rows;
}

void GaussianRayIndexGenerator::ApplyRows(
    const std::vector<const domain::splat::GaussianSet*>& parts,
    const std::vector<Eigen::Index>& source_rows, const std::vector<int>& part_of_row,
    GaussianRayIndex* index, Eigen::MatrixXf* half_extents) {
  const Eigen::Index count = static_cast<Eigen::Index>(source_rows.size());
  index->means().resize(count, 3);
  index->inverse_covariances().resize(count, kInverseCovarianceColumnCount_);
  index->opacities().resize(count);
  half_extents->resize(count, 3);
  tbb::parallel_for(
      tbb::blocked_range<Eigen::Index>(0, count, kRowsPerTask_),
      [&parts, &source_rows, &part_of_row, index,
       half_extents](const tbb::blocked_range<Eigen::Index>& rows) {
        for (Eigen::Index row = rows.begin(); row < rows.end(); ++row) {
          const std::size_t kept = static_cast<std::size_t>(row);
          const domain::splat::GaussianSet& gaussians = *parts[part_of_row[kept]];
          const Eigen::Index source = source_rows[kept];
          const float opacity =
              OpacityLogitConverter::ToOpacity(gaussians.logit_opacities()(source));
          const Eigen::Matrix3f axes =
              RotationMatrixCalculator::Run(gaussians.rotations().row(source).transpose());
          const Eigen::Vector3f scales =
              gaussians.log_scales().row(source).transpose().array().exp().max(kMinScale_);
          const Eigen::Matrix3f inverse =
              axes * scales.array().square().inverse().matrix().asDiagonal() * axes.transpose();
          const float reach =
              std::min(kMaxReachSigmas_, std::sqrt(2.0f * std::log(opacity / kMinAlpha_)));
          const Eigen::Vector3f axis_spread = (axes * scales.asDiagonal()).rowwise().norm();
          index->means().row(row) = gaussians.positions().row(source);
          index->inverse_covariances().row(row) << inverse(0, 0), inverse(0, 1), inverse(0, 2),
              inverse(1, 1), inverse(1, 2), inverse(2, 2);
          index->opacities()(row) = opacity;
          half_extents->row(row) = (reach * axis_spread).transpose();
        }
      });
}

float GaussianRayIndexGenerator::CalculateBaseCellSize(const Eigen::MatrixXf& half_extents) {
  std::vector<float> reaches(static_cast<std::size_t>(half_extents.rows()));
  for (Eigen::Index row = 0; row < half_extents.rows(); ++row) {
    reaches[static_cast<std::size_t>(row)] = half_extents.row(row).maxCoeff();
  }
  return kBaseCellReachRatio_ * MedianCalculator::Run(std::move(reaches));
}

void GaussianRayIndexGenerator::ApplyCells(const Eigen::MatrixXf& half_extents,
                                           float base_cell_size, GaussianRayIndex* index) {
  std::vector<float>& cell_sizes = index->cell_sizes();
  cell_sizes.clear();
  float cell_size = base_cell_size;
  for (int level = 0; level < kMaxLevelCount_; ++level) {
    cell_sizes.push_back(cell_size);
    cell_size *= kLevelGrowth_;
  }
  index->levels().assign(cell_sizes.size(), GaussianRayIndex::CellMap());
  const Eigen::MatrixXf& means = index->means();
  Eigen::Vector3f bounds_low = Eigen::Vector3f::Constant(std::numeric_limits<float>::infinity());
  Eigen::Vector3f bounds_high = -bounds_low;
  for (Eigen::Index row = 0; row < means.rows(); ++row) {
    const Eigen::Vector3f center = means.row(row).transpose();
    const Eigen::Vector3f reach = half_extents.row(row).transpose();
    if (!center.allFinite() || !reach.allFinite()) {
      continue;
    }
    const Eigen::Vector3f low = center - reach;
    const Eigen::Vector3f high = center + reach;
    bounds_low = bounds_low.cwiseMin(low);
    bounds_high = bounds_high.cwiseMax(high);
    const int level = CalculateLevel(low, high, base_cell_size);
    const float size = cell_sizes[static_cast<std::size_t>(level)];
    const spatial_hash::IndexGrid grid(size);
    const spatial_hash::Index first = grid.toIndex(low);
    const spatial_hash::Index last = grid.toIndex(high);
    GaussianRayIndex::CellMap& cells = index->levels()[static_cast<std::size_t>(level)];
    for (int x = first.x(); x <= last.x(); ++x) {
      for (int y = first.y(); y <= last.y(); ++y) {
        for (int z = first.z(); z <= last.z(); ++z) {
          cells[spatial_hash::Index(x, y, z)].push_back(static_cast<std::uint32_t>(row));
        }
      }
    }
  }
  while (!index->levels().empty() && index->levels().back().empty()) {
    index->levels().pop_back();
    cell_sizes.pop_back();
  }
  index->set_low(bounds_low);
  index->set_high(bounds_high);
}

int GaussianRayIndexGenerator::CalculateLevel(const Eigen::Vector3f& low,
                                              const Eigen::Vector3f& high, float base_cell_size) {
  float cell_size = base_cell_size;
  for (int level = 0; level < kMaxLevelCount_ - 1; ++level) {
    if (FitsCells(low, high, cell_size)) {
      return level;
    }
    cell_size *= kLevelGrowth_;
  }
  return kMaxLevelCount_ - 1;
}

bool GaussianRayIndexGenerator::FitsCells(const Eigen::Vector3f& low, const Eigen::Vector3f& high,
                                          float cell_size) {
  const spatial_hash::IndexGrid grid(cell_size);
  const spatial_hash::Index first = grid.toIndex(low);
  const spatial_hash::Index last = grid.toIndex(high);
  return ((last - first).array() < kMaxCellsPerAxis_).all();
}

}  // namespace phase::core::geometry
