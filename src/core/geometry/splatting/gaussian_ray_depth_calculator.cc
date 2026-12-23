#include "core/geometry/splatting/gaussian_ray_depth_calculator.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include "wrapped_external/tbb_include.h"

namespace phase::core::geometry {

Eigen::VectorXf GaussianRayDepthCalculator::Run(const GaussianRayIndex& index,
                                                const Eigen::Vector3f& origin,
                                                const Eigen::MatrixXf& directions,
                                                float max_distance) {
  Eigen::VectorXf depths = Eigen::VectorXf::Zero(directions.rows());
  if (index.IsEmpty() || !origin.allFinite() || !(max_distance > 0.0f) || directions.cols() != 3) {
    return depths;
  }
  const float reachable = CalculateReachableDistance(index, origin, max_distance);
  tbb::parallel_for(
      tbb::blocked_range<Eigen::Index>(0, directions.rows(), kRaysPerTask_),
      [&index, &origin, &directions, reachable,
       &depths](const tbb::blocked_range<Eigen::Index>& rays) {
        for (Eigen::Index ray = rays.begin(); ray < rays.end(); ++ray) {
          const Eigen::Vector3f direction = directions.row(ray).transpose().normalized();
          depths(ray) =
              direction.allFinite() ? CalculateRayDepth(index, origin, direction, reachable) : 0.0f;
        }
      });
  return depths;
}

float GaussianRayDepthCalculator::CalculateReachableDistance(const GaussianRayIndex& index,
                                                             const Eigen::Vector3f& origin,
                                                             float max_distance) {
  const Eigen::Vector3f farthest =
      (index.low() - origin).cwiseAbs().cwiseMax((index.high() - origin).cwiseAbs());
  return std::min(max_distance, farthest.norm());
}

float GaussianRayDepthCalculator::CalculateRayDepth(const GaussianRayIndex& index,
                                                    const Eigen::Vector3f& origin,
                                                    const Eigen::Vector3f& direction,
                                                    float max_distance) {
  std::vector<LevelWalk> walks = CalculateWalks(index, origin, direction);
  std::vector<RayHit> pending;
  Composite composite;
  while (!walks.empty() && !composite.is_done) {
    const std::size_t nearest = CalculateNearestWalk(walks);
    LevelWalk& walk = walks[nearest];
    if (walk.entry > max_distance) {
      break;
    }
    ApplyCellHits(index, walk, origin, direction, max_distance, &pending);
    AdvanceWalk(&walk);
    ApplyHitsBefore(walks[CalculateNearestWalk(walks)].entry, &pending, &composite);
  }
  if (!composite.is_done) {
    ApplyHitsBefore(max_distance, &pending, &composite);
  }
  if (!composite.is_done) {
    return 0.0f;
  }
  const float depth = CalculateContinuousDepth(composite.taken, pending);
  return depth <= max_distance ? depth : 0.0f;
}

std::vector<GaussianRayDepthCalculator::LevelWalk> GaussianRayDepthCalculator::CalculateWalks(
    const GaussianRayIndex& index, const Eigen::Vector3f& origin,
    const Eigen::Vector3f& direction) {
  std::vector<LevelWalk> walks;
  for (std::size_t level = 0; level < index.levels().size(); ++level) {
    if (index.levels()[level].empty()) {
      continue;
    }
    LevelWalk walk;
    walk.level = level;
    walk.cell_size = index.cell_sizes()[level];
    const spatial_hash::IndexGrid grid(walk.cell_size);
    walk.cell = grid.toIndex(origin);
    for (int axis = 0; axis < 3; ++axis) {
      const float component = direction(axis);
      if (component == 0.0f) {
        walk.next_crossing(axis) = std::numeric_limits<float>::infinity();
        walk.crossing_step(axis) = std::numeric_limits<float>::infinity();
        continue;
      }
      walk.step(axis) = component > 0.0f ? 1 : -1;
      const float boundary =
          static_cast<float>(walk.cell(axis) + (component > 0.0f ? 1 : 0)) * walk.cell_size;
      walk.next_crossing(axis) = (boundary - origin(axis)) / component;
      walk.crossing_step(axis) = walk.cell_size / std::abs(component);
    }
    walks.push_back(walk);
  }
  return walks;
}

std::size_t GaussianRayDepthCalculator::CalculateNearestWalk(const std::vector<LevelWalk>& walks) {
  std::size_t nearest = 0;
  for (std::size_t walk = 1; walk < walks.size(); ++walk) {
    if (walks[walk].entry < walks[nearest].entry) {
      nearest = walk;
    }
  }
  return nearest;
}

void GaussianRayDepthCalculator::ApplyCellHits(const GaussianRayIndex& index, const LevelWalk& walk,
                                               const Eigen::Vector3f& origin,
                                               const Eigen::Vector3f& direction, float max_distance,
                                               std::vector<RayHit>* pending) {
  const GaussianRayIndex::CellMap& cells = index.levels()[walk.level];
  const auto it = cells.find(spatial_hash::Index(walk.cell.x(), walk.cell.y(), walk.cell.z()));
  if (it == cells.end()) {
    return;
  }
  const Eigen::MatrixXf& means = index.means();
  const Eigen::MatrixXf& inverses = index.inverse_covariances();
  const Eigen::VectorXf& opacities = index.opacities();
  for (const std::uint32_t gaussian : it->second) {
    const Eigen::Index row = static_cast<Eigen::Index>(gaussian);
    Eigen::Matrix3f inverse;
    inverse << inverses(row, 0), inverses(row, 1), inverses(row, 2), inverses(row, 1),
        inverses(row, 3), inverses(row, 4), inverses(row, 2), inverses(row, 4), inverses(row, 5);
    const Eigen::Vector3f offset = means.row(row).transpose() - origin;
    const Eigen::Vector3f weighted_direction = inverse * direction;
    const float denominator = direction.dot(weighted_direction);
    if (!(denominator > 0.0f)) {
      continue;
    }
    const float distance = offset.dot(weighted_direction) / denominator;
    if (!(distance > 0.0f) || distance > max_distance) {
      continue;
    }
    const Eigen::Vector3f point = origin + distance * direction;
    if (!IsHitInCell(point, walk)) {
      continue;
    }
    const Eigen::Vector3f miss = offset - distance * direction;
    const float alpha =
        std::min(kMaxAlpha_, opacities(row) * std::exp(-0.5f * miss.dot(inverse * miss)));
    if (alpha >= GaussianRayIndexGenerator::kMinAlpha_) {
      RayHit hit;
      hit.distance = distance;
      hit.alpha = alpha;
      hit.spread = 1.0f / std::sqrt(denominator);
      pending->push_back(hit);
      std::push_heap(pending->begin(), pending->end(), IsLaterHit);
    }
  }
}

bool GaussianRayDepthCalculator::IsHitInCell(const Eigen::Vector3f& point, const LevelWalk& walk) {
  const spatial_hash::IndexGrid grid(walk.cell_size);
  const spatial_hash::Index cell = grid.toIndex(point);
  return cell.x() == walk.cell.x() && cell.y() == walk.cell.y() && cell.z() == walk.cell.z();
}

void GaussianRayDepthCalculator::AdvanceWalk(LevelWalk* walk) {
  Eigen::Index axis = 0;
  walk->next_crossing.minCoeff(&axis);
  walk->entry = walk->next_crossing(axis);
  walk->cell(axis) += walk->step(axis);
  walk->next_crossing(axis) += walk->crossing_step(axis);
}

void GaussianRayDepthCalculator::ApplyHitsBefore(float frontier, std::vector<RayHit>* pending,
                                                 Composite* composite) {
  while (!pending->empty() && !composite->is_done && pending->front().distance <= frontier) {
    std::pop_heap(pending->begin(), pending->end(), IsLaterHit);
    const RayHit hit = pending->back();
    pending->pop_back();
    const float next = composite->transmittance * (1.0f - hit.alpha);
    composite->is_done = next < kMedianTransmittance_;
    composite->transmittance = next;
    composite->taken.push_back(hit);
  }
}

bool GaussianRayDepthCalculator::IsLaterHit(const RayHit& left, const RayHit& right) {
  return left.distance > right.distance;
}

float GaussianRayDepthCalculator::CalculateContinuousDepth(const std::vector<RayHit>& taken,
                                                           const std::vector<RayHit>& pending) {
  float lower = std::numeric_limits<float>::infinity();
  float upper = 0.0f;
  for (const RayHit& hit : taken) {
    lower = std::min(lower, hit.distance - kSpreadReach_ * hit.spread);
    upper = std::max(upper, hit.distance + kSpreadReach_ * hit.spread);
  }
  lower = std::max(lower, 0.0f);
  for (int step = 0; step < kBisectionStepCount_; ++step) {
    const float middle = 0.5f * (lower + upper);
    if (CalculateTransmittance(taken, pending, middle) >= kMedianTransmittance_) {
      lower = middle;
    } else {
      upper = middle;
    }
  }
  return upper;
}

float GaussianRayDepthCalculator::CalculateTransmittance(const std::vector<RayHit>& taken,
                                                         const std::vector<RayHit>& pending,
                                                         float distance) {
  float transmittance = 1.0f;
  for (const RayHit& hit : taken) {
    transmittance *= 1.0f - hit.alpha * CalculateHitShare(hit, distance);
  }
  for (const RayHit& hit : pending) {
    transmittance *= 1.0f - hit.alpha * CalculateHitShare(hit, distance);
  }
  return transmittance;
}

float GaussianRayDepthCalculator::CalculateHitShare(const RayHit& hit, float distance) {
  const float offset = (distance - hit.distance) / hit.spread;
  if (offset < -kSpreadReach_) {
    return 0.0f;
  }
  return 0.5f * std::erfc(-offset * kInverseSquareRootTwo_);
}

}  // namespace phase::core::geometry
