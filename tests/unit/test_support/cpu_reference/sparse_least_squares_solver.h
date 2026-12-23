#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPARSE_LEAST_SQUARES_SOLVER_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPARSE_LEAST_SQUARES_SOLVER_H_

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stop_token>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"
#include "wrapped_external/tbb_include.h"

namespace phase::infrastructure::sfm {

class SparseLeastSquaresOptions {
 public:
  double initial_radius = 1e4;
  double max_radius = 1e10;
  std::size_t max_iteration_count = 100;
  double linear_tolerance = 1e-5;
  std::size_t max_linear_iteration_count = 2000;
};

class SparseLeastSquaresSummary {
 public:
  std::size_t iteration_count = 0;
  std::size_t linear_iteration_count = 0;
  double initial_cost = 0.0;
  double final_cost = 0.0;
  bool is_stopped = false;
  std::vector<double> costs;
  std::vector<std::size_t> linear_iterations;
};

template <typename Problem>
class SparseLeastSquaresSolver {
 public:
  using Scalar = typename Problem::Scalar;

  static SparseLeastSquaresSummary Run(Problem* problem, const SparseLeastSquaresOptions& options,
                                       std::stop_token stop_token) {
    SparseLeastSquaresSolver solver(problem, options);
    return solver.Minimize(stop_token);
  }

 private:
  static constexpr int kResidualSize_ = Problem::kResidualSize_;
  static constexpr int kCameraSize_ = Problem::kCameraSize_;
  static constexpr int kSharedSize_ = Problem::kSharedSize_;
  static constexpr int kPointSize_ = 3;
  static constexpr double kMinDiagonal_ = 1e-6;
  static constexpr double kMinRadius_ = 1e-6;
  static constexpr double kFirstRadiusDecrease_ = 1.0 / 16.0;
  static constexpr double kGoodStepQuality_ = 0.5;
  static constexpr double kPoorStepQuality_ = 1e-3;
  static constexpr std::size_t kMaxRejectionCount_ = 30;
  static constexpr std::size_t kCostWindow_ = 4;
  static constexpr double kCostWindowTolerance_ = 5e-4;
  static constexpr std::size_t kObservationsPerTask_ = 2048;
  static constexpr std::size_t kBlocksPerTask_ = 256;

  using Vector = Eigen::Matrix<Scalar, Eigen::Dynamic, 1>;
  using Residual = Eigen::Matrix<Scalar, kResidualSize_, 1>;
  using CameraJacobian = Eigen::Matrix<Scalar, kResidualSize_, kCameraSize_>;
  using SharedJacobian = Eigen::Matrix<Scalar, kResidualSize_, kSharedSize_>;
  using PointJacobian = Eigen::Matrix<Scalar, kResidualSize_, kPointSize_>;
  using CameraBlock = Eigen::Matrix<Scalar, kCameraSize_, kCameraSize_>;
  using SharedBlock = Eigen::Matrix<Scalar, kSharedSize_, kSharedSize_>;
  using PointBlock = Eigen::Matrix<Scalar, kPointSize_, kPointSize_>;
  using CameraStep = Eigen::Matrix<Scalar, kCameraSize_, 1>;
  using SharedStep = Eigen::Matrix<Scalar, kSharedSize_, 1>;
  using PointStep = Eigen::Matrix<Scalar, kPointSize_, 1>;
  using PointSharedBlock = Eigen::Matrix<Scalar, kPointSize_, kSharedSize_>;

  struct Observation {
    Residual residual = Residual::Zero();
    CameraJacobian camera = CameraJacobian::Zero();
    SharedJacobian shared = SharedJacobian::Zero();
    PointJacobian point = PointJacobian::Zero();
  };

  SparseLeastSquaresSolver(Problem* problem, const SparseLeastSquaresOptions& options)
      : problem_(*problem),
        options_(options),
        observation_count_(problem->observation_count()),
        camera_count_(problem->camera_count()),
        shared_count_(problem->shared_count()),
        point_count_(problem->point_count()),
        camera_offset_(0),
        shared_offset_(camera_count_ * kCameraSize_),
        point_offset_(shared_offset_ + shared_count_ * kSharedSize_),
        variable_count_(point_offset_ + point_count_ * kPointSize_) {
    observations_.resize(observation_count_);
    camera_offsets_.assign(camera_count_ + 1, 0);
    for (std::size_t observation = 0; observation < observation_count_; ++observation) {
      ++camera_offsets_[problem_.camera_of(observation) + 1];
    }
    for (std::size_t camera = 0; camera < camera_count_; ++camera) {
      camera_offsets_[camera + 1] += camera_offsets_[camera];
    }
    camera_observations_.resize(observation_count_);
    std::vector<std::uint32_t> next(camera_offsets_.begin(), camera_offsets_.end() - 1);
    for (std::size_t observation = 0; observation < observation_count_; ++observation) {
      camera_observations_[next[problem_.camera_of(observation)]++] =
          static_cast<std::uint32_t>(observation);
    }
  }

  SparseLeastSquaresSummary Minimize(std::stop_token stop_token) {
    SparseLeastSquaresSummary summary;
    double cost = TotalCost();
    summary.initial_cost = cost;
    summary.costs.push_back(cost);
    double radius = options_.initial_radius;
    double radius_decrease = kFirstRadiusDecrease_;
    std::size_t rejection_count = 0;
    while (summary.iteration_count < options_.max_iteration_count) {
      if (stop_token.stop_requested()) {
        summary.is_stopped = true;
        break;
      }
      const Scalar damping = static_cast<Scalar>(1.0 / radius);
      Linearize(damping);
      Vector step = Vector::Zero(static_cast<Eigen::Index>(variable_count_));
      const std::size_t linear_iteration_count = Solve(&step);
      summary.linear_iteration_count += linear_iteration_count;
      summary.linear_iterations.push_back(linear_iteration_count);
      const double predicted_decrease = PredictedDecrease(step);
      problem_.Update(step.segment(camera_offset_, camera_count_ * kCameraSize_),
                      step.segment(shared_offset_, shared_count_ * kSharedSize_),
                      step.segment(point_offset_, point_count_ * kPointSize_));
      const double candidate_cost = TotalCost();
      ++summary.iteration_count;
      if (!(candidate_cost <= cost) && rejection_count < kMaxRejectionCount_) {
        problem_.Revert();
        ++rejection_count;
        radius = std::max(radius * radius_decrease, kMinRadius_);
        radius_decrease *= 0.5;
        continue;
      }
      const double quality = (cost - candidate_cost) / predicted_decrease;
      rejection_count = 0;
      if (quality > kGoodStepQuality_) {
        radius = std::min(2.0 * radius, options_.max_radius);
        radius_decrease = kFirstRadiusDecrease_;
      } else if (quality > kPoorStepQuality_) {
        radius_decrease = kFirstRadiusDecrease_;
      } else {
        radius = std::max(radius * radius_decrease, kMinRadius_);
        radius_decrease *= 0.5;
      }
      const bool is_unchanged = candidate_cost == cost;
      cost = candidate_cost;
      summary.costs.push_back(cost);
      if (is_unchanged || HasConverged(summary.costs)) {
        break;
      }
    }
    summary.final_cost = cost;
    return summary;
  }

  static bool HasConverged(const std::vector<double>& costs) {
    if (costs.size() < 2 * kCostWindow_) {
      return false;
    }
    double previous = 0.0;
    double latest = 0.0;
    for (std::size_t index = 0; index < kCostWindow_; ++index) {
      latest += costs[costs.size() - 1 - index];
      previous += costs[costs.size() - 1 - kCostWindow_ - index];
    }
    return std::abs(previous - latest) < kCostWindowTolerance_ * previous;
  }

  double TotalCost() const {
    const std::size_t task_count =
        (observation_count_ + kObservationsPerTask_ - 1) / kObservationsPerTask_;
    std::vector<double> partial(task_count, 0.0);
    tbb::parallel_for(std::size_t{0}, task_count, [this, &partial](std::size_t task) {
      const std::size_t end = std::min(observation_count_, (task + 1) * kObservationsPerTask_);
      double sum = 0.0;
      for (std::size_t observation = task * kObservationsPerTask_; observation < end;
           ++observation) {
        sum += problem_.Cost(observation);
      }
      partial[task] = sum;
    });
    double total = 0.0;
    for (const double value : partial) {
      total += value;
    }
    return total;
  }

  void Linearize(Scalar damping) {
    problem_.Prepare(damping);
    tbb::parallel_for(tbb::blocked_range<std::size_t>(0, observation_count_, kObservationsPerTask_),
                      [this](const tbb::blocked_range<std::size_t>& range) {
                        for (std::size_t observation = range.begin(); observation < range.end();
                             ++observation) {
                          Observation& values = observations_[observation];
                          if (!problem_.Linearize(observation, &values.residual, &values.camera,
                                                  &values.shared, &values.point)) {
                            values = Observation();
                          }
                        }
                      });
    CalculatePointBlocks(damping);
    CalculateCameraBlocks(damping);
    CalculateSharedBlocks(damping);
    CalculateSchurPreconditioner();
  }

  template <int Size>
  static Eigen::Matrix<Scalar, Size, 1> ExtraDiagonal(
      const Eigen::Matrix<Scalar, Size, Size>& block, Scalar damping) {
    Eigen::Matrix<Scalar, Size, 1> extra;
    for (int index = 0; index < Size; ++index) {
      const Scalar clamped = std::max(block(index, index), static_cast<Scalar>(kMinDiagonal_));
      extra(index) = clamped * (Scalar{1} + damping) - block(index, index);
    }
    return extra;
  }

  void CalculatePointBlocks(Scalar damping) {
    point_gradients_.resize(point_count_);
    point_blocks_.resize(point_count_);
    point_extra_.resize(point_count_);
    point_inverses_.resize(point_count_);
    point_shared_.resize(shared_count_ > 0 ? point_count_ : 0);
    tbb::parallel_for(tbb::blocked_range<std::size_t>(0, point_count_, kBlocksPerTask_),
                      [this, damping](const tbb::blocked_range<std::size_t>& range) {
                        for (std::size_t point = range.begin(); point < range.end(); ++point) {
                          PointStep gradient = PointStep::Zero();
                          PointBlock block = PointBlock::Zero();
                          PointSharedBlock coupling = PointSharedBlock::Zero();
                          for (std::size_t observation = problem_.point_begin(point);
                               observation < problem_.point_end(point); ++observation) {
                            const Observation& values = observations_[observation];
                            gradient += values.point.transpose() * values.residual;
                            block += values.point.transpose() * values.point;
                            coupling += values.point.transpose() * values.shared;
                          }
                          point_gradients_[point] = gradient;
                          point_blocks_[point] = block;
                          point_extra_[point] = ExtraDiagonal<kPointSize_>(block, damping);
                          PointBlock damped = block;
                          damped.diagonal() += point_extra_[point];
                          point_inverses_[point] = damped.inverse();
                          if (shared_count_ > 0) {
                            point_shared_[point] = coupling;
                          }
                        }
                      });
  }

  void CalculateCameraBlocks(Scalar damping) {
    camera_gradients_.resize(camera_count_);
    camera_blocks_.resize(camera_count_);
    camera_extra_.resize(camera_count_);
    tbb::parallel_for(tbb::blocked_range<std::size_t>(0, camera_count_, 1),
                      [this, damping](const tbb::blocked_range<std::size_t>& range) {
                        for (std::size_t camera = range.begin(); camera < range.end(); ++camera) {
                          CameraStep gradient = CameraStep::Zero();
                          CameraBlock block = CameraBlock::Zero();
                          for (std::uint32_t slot = camera_offsets_[camera];
                               slot < camera_offsets_[camera + 1]; ++slot) {
                            const Observation& values = observations_[camera_observations_[slot]];
                            gradient += values.camera.transpose() * values.residual;
                            block += values.camera.transpose() * values.camera;
                          }
                          camera_gradients_[camera] = gradient;
                          camera_blocks_[camera] = block;
                          camera_extra_[camera] = ExtraDiagonal<kCameraSize_>(block, damping);
                        }
                      });
  }

  void CalculateSharedBlocks(Scalar damping) {
    shared_gradients_.assign(shared_count_, SharedStep::Zero());
    shared_blocks_.assign(shared_count_, SharedBlock::Zero());
    shared_extra_.assign(shared_count_, SharedStep::Zero());
    if (shared_count_ == 0) {
      return;
    }
    std::vector<SharedStep> gradients(camera_count_, SharedStep::Zero());
    std::vector<SharedBlock> blocks(camera_count_, SharedBlock::Zero());
    tbb::parallel_for(std::size_t{0}, camera_count_,
                      [this, &gradients, &blocks](std::size_t camera) {
                        for (std::uint32_t slot = camera_offsets_[camera];
                             slot < camera_offsets_[camera + 1]; ++slot) {
                          const Observation& values = observations_[camera_observations_[slot]];
                          gradients[camera] += values.shared.transpose() * values.residual;
                          blocks[camera] += values.shared.transpose() * values.shared;
                        }
                      });
    for (std::size_t camera = 0; camera < camera_count_; ++camera) {
      shared_gradients_[problem_.shared_of_camera(camera)] += gradients[camera];
      shared_blocks_[problem_.shared_of_camera(camera)] += blocks[camera];
    }
    for (std::size_t shared = 0; shared < shared_count_; ++shared) {
      shared_extra_[shared] = ExtraDiagonal<kSharedSize_>(shared_blocks_[shared], damping);
    }
  }

  void CalculateSchurPreconditioner() {
    camera_preconditioners_.resize(camera_count_);
    shared_preconditioners_.resize(shared_count_);
    tbb::parallel_for(std::size_t{0}, camera_count_, [this](std::size_t camera) {
      CameraBlock reduced = camera_blocks_[camera];
      reduced.diagonal() += camera_extra_[camera];
      for (std::uint32_t slot = camera_offsets_[camera]; slot < camera_offsets_[camera + 1];
           ++slot) {
        const std::size_t observation = camera_observations_[slot];
        const Observation& values = observations_[observation];
        const Eigen::Matrix<Scalar, kPointSize_, kCameraSize_> coupling =
            values.point.transpose() * values.camera;
        reduced -=
            coupling.transpose() * point_inverses_[problem_.point_of(observation)] * coupling;
      }
      camera_preconditioners_[camera] = reduced.inverse();
    });
    for (std::size_t shared = 0; shared < shared_count_; ++shared) {
      SharedBlock reduced = shared_blocks_[shared];
      reduced.diagonal() += shared_extra_[shared];
      shared_preconditioners_[shared] = reduced;
    }
    if (shared_count_ > 0) {
      for (std::size_t point = 0; point < point_count_; ++point) {
        if (problem_.point_begin(point) == problem_.point_end(point)) {
          continue;
        }
        const std::size_t shared =
            problem_.shared_of_camera(problem_.camera_of(problem_.point_begin(point)));
        shared_preconditioners_[shared] -=
            point_shared_[point].transpose() * point_inverses_[point] * point_shared_[point];
      }
    }
    for (std::size_t shared = 0; shared < shared_count_; ++shared) {
      shared_preconditioners_[shared] = shared_preconditioners_[shared].inverse().eval();
    }
  }

  std::size_t Solve(Vector* step) {
    const std::size_t reduced_count = point_offset_;
    Vector zero = Vector::Zero(static_cast<Eigen::Index>(reduced_count));
    Vector right_hand_side(static_cast<Eigen::Index>(reduced_count));
    std::vector<PointStep> eliminated(point_count_);
    for (std::size_t point = 0; point < point_count_; ++point) {
      eliminated[point] = point_inverses_[point] * point_gradients_[point];
    }
    AccumulateReduced(zero, eliminated, &right_hand_side);
    for (std::size_t camera = 0; camera < camera_count_; ++camera) {
      right_hand_side.template segment<kCameraSize_>(camera_offset_ + camera * kCameraSize_) =
          -(camera_gradients_[camera] +
            right_hand_side.template segment<kCameraSize_>(camera_offset_ + camera * kCameraSize_));
    }
    for (std::size_t shared = 0; shared < shared_count_; ++shared) {
      right_hand_side.template segment<kSharedSize_>(shared_offset_ + shared * kSharedSize_) =
          -(shared_gradients_[shared] +
            right_hand_side.template segment<kSharedSize_>(shared_offset_ + shared * kSharedSize_));
    }
    Vector reduced_step = Vector::Zero(static_cast<Eigen::Index>(reduced_count));
    const std::size_t iteration_count =
        ConjugateGradient(right_hand_side, reduced_count, &reduced_step);
    step->head(static_cast<Eigen::Index>(reduced_count)) = reduced_step;
    BackSubstitute(reduced_step, step);
    return iteration_count;
  }

  std::size_t ConjugateGradient(const Vector& right_hand_side, std::size_t size, Vector* solution) {
    Vector residual = right_hand_side;
    Vector preconditioned(static_cast<Eigen::Index>(size));
    ApplyPreconditioner(residual, &preconditioned);
    Vector direction = preconditioned;
    Vector product(static_cast<Eigen::Index>(size));
    double residual_dot = static_cast<double>(residual.dot(preconditioned));
    const double target = options_.linear_tolerance * static_cast<double>(right_hand_side.norm());
    std::size_t iteration = 0;
    while (iteration<options_.max_linear_iteration_count&& static_cast<double>(residual.norm())>
               target) {
      ApplyNormalMatrix(direction, &product);
      const double curvature = static_cast<double>(direction.dot(product));
      if (!(curvature > 0.0)) {
        break;
      }
      const Scalar alpha = static_cast<Scalar>(residual_dot / curvature);
      *solution += alpha * direction;
      residual -= alpha * product;
      ApplyPreconditioner(residual, &preconditioned);
      const double next_dot = static_cast<double>(residual.dot(preconditioned));
      direction = preconditioned + static_cast<Scalar>(next_dot / residual_dot) * direction;
      residual_dot = next_dot;
      ++iteration;
    }
    return iteration;
  }

  void ApplyPreconditioner(const Vector& input, Vector* output) const {
    for (std::size_t camera = 0; camera < camera_count_; ++camera) {
      const Eigen::Index offset = static_cast<Eigen::Index>(camera_offset_ + camera * kCameraSize_);
      output->template segment<kCameraSize_>(offset) =
          camera_preconditioners_[camera] * input.template segment<kCameraSize_>(offset);
    }
    for (std::size_t shared = 0; shared < shared_count_; ++shared) {
      const Eigen::Index offset = static_cast<Eigen::Index>(shared_offset_ + shared * kSharedSize_);
      output->template segment<kSharedSize_>(offset) =
          shared_preconditioners_[shared] * input.template segment<kSharedSize_>(offset);
    }
  }

  void ApplyNormalMatrix(const Vector& input, Vector* output) {
    std::vector<PointStep> eliminated(point_count_);
    tbb::parallel_for(tbb::blocked_range<std::size_t>(0, point_count_, kBlocksPerTask_),
                      [this, &input, &eliminated](const tbb::blocked_range<std::size_t>& range) {
                        for (std::size_t point = range.begin(); point < range.end(); ++point) {
                          PointStep sum = PointStep::Zero();
                          for (std::size_t observation = problem_.point_begin(point);
                               observation < problem_.point_end(point); ++observation) {
                            sum += observations_[observation].point.transpose() *
                                   ReducedProduct(input, observation);
                          }
                          eliminated[point] = point_inverses_[point] * sum;
                        }
                      });
    AccumulateReduced(input, eliminated, output);
    for (std::size_t camera = 0; camera < camera_count_; ++camera) {
      const Eigen::Index offset = static_cast<Eigen::Index>(camera_offset_ + camera * kCameraSize_);
      output->template segment<kCameraSize_>(offset) +=
          camera_extra_[camera].cwiseProduct(input.template segment<kCameraSize_>(offset));
    }
    for (std::size_t shared = 0; shared < shared_count_; ++shared) {
      const Eigen::Index offset = static_cast<Eigen::Index>(shared_offset_ + shared * kSharedSize_);
      output->template segment<kSharedSize_>(offset) +=
          shared_extra_[shared].cwiseProduct(input.template segment<kSharedSize_>(offset));
    }
  }

  Residual ReducedProduct(const Vector& input, std::size_t observation) const {
    const Observation& values = observations_[observation];
    Residual product =
        values.camera * input.template segment<kCameraSize_>(static_cast<Eigen::Index>(
                            camera_offset_ + problem_.camera_of(observation) * kCameraSize_));
    if (shared_count_ > 0) {
      product += values.shared *
                 input.template segment<kSharedSize_>(static_cast<Eigen::Index>(
                     shared_offset_ +
                     problem_.shared_of_camera(problem_.camera_of(observation)) * kSharedSize_));
    }
    return product;
  }

  void AccumulateReduced(const Vector& input, const std::vector<PointStep>& eliminated,
                         Vector* output) {
    std::vector<SharedStep> shared_partial(shared_count_ > 0 ? camera_count_ : 0);
    tbb::parallel_for(
        std::size_t{0}, camera_count_,
        [this, &input, &eliminated, output, &shared_partial](std::size_t camera) {
          CameraStep camera_sum = CameraStep::Zero();
          SharedStep shared_sum = SharedStep::Zero();
          for (std::uint32_t slot = camera_offsets_[camera]; slot < camera_offsets_[camera + 1];
               ++slot) {
            const std::size_t observation = camera_observations_[slot];
            const Observation& values = observations_[observation];
            const Residual product = ReducedProduct(input, observation) -
                                     values.point * eliminated[problem_.point_of(observation)];
            camera_sum += values.camera.transpose() * product;
            shared_sum += values.shared.transpose() * product;
          }
          output->template segment<kCameraSize_>(
              static_cast<Eigen::Index>(camera_offset_ + camera * kCameraSize_)) = camera_sum;
          if (shared_count_ > 0) {
            shared_partial[camera] = shared_sum;
          }
        });
    for (std::size_t shared = 0; shared < shared_count_; ++shared) {
      output->template segment<kSharedSize_>(
          static_cast<Eigen::Index>(shared_offset_ + shared * kSharedSize_)) = SharedStep::Zero();
    }
    for (std::size_t camera = 0; camera < shared_partial.size(); ++camera) {
      output->template segment<kSharedSize_>(static_cast<Eigen::Index>(
          shared_offset_ + problem_.shared_of_camera(camera) * kSharedSize_)) +=
          shared_partial[camera];
    }
  }

  void BackSubstitute(const Vector& reduced_step, Vector* step) const {
    tbb::parallel_for(tbb::blocked_range<std::size_t>(0, point_count_, kBlocksPerTask_),
                      [this, &reduced_step, step](const tbb::blocked_range<std::size_t>& range) {
                        for (std::size_t point = range.begin(); point < range.end(); ++point) {
                          PointStep sum = point_gradients_[point];
                          for (std::size_t observation = problem_.point_begin(point);
                               observation < problem_.point_end(point); ++observation) {
                            sum += observations_[observation].point.transpose() *
                                   ReducedProduct(reduced_step, observation);
                          }
                          step->template segment<kPointSize_>(
                              static_cast<Eigen::Index>(point_offset_ + point * kPointSize_)) =
                              -(point_inverses_[point] * sum);
                        }
                      });
  }

  double PredictedDecrease(const Vector& step) const {
    double decrease = 0.0;
    for (std::size_t observation = 0; observation < observation_count_; ++observation) {
      const Observation& values = observations_[observation];
      const Residual moved =
          values.residual + ReducedProduct(step, observation) +
          values.point * step.template segment<kPointSize_>(static_cast<Eigen::Index>(
                             point_offset_ + problem_.point_of(observation) * kPointSize_));
      decrease += static_cast<double>(values.residual.squaredNorm()) -
                  static_cast<double>(moved.squaredNorm());
    }
    return decrease;
  }

  Problem& problem_;
  SparseLeastSquaresOptions options_;
  std::size_t observation_count_;
  std::size_t camera_count_;
  std::size_t shared_count_;
  std::size_t point_count_;
  std::size_t camera_offset_;
  std::size_t shared_offset_;
  std::size_t point_offset_;
  std::size_t variable_count_;
  std::vector<Observation> observations_;
  std::vector<std::uint32_t> camera_offsets_;
  std::vector<std::uint32_t> camera_observations_;
  std::vector<PointStep> point_gradients_;
  std::vector<PointBlock> point_blocks_;
  std::vector<PointStep> point_extra_;
  std::vector<PointBlock> point_inverses_;
  std::vector<PointSharedBlock> point_shared_;
  std::vector<CameraStep> camera_gradients_;
  std::vector<CameraBlock> camera_blocks_;
  std::vector<CameraStep> camera_extra_;
  std::vector<CameraBlock> camera_preconditioners_;
  std::vector<SharedStep> shared_gradients_;
  std::vector<SharedBlock> shared_blocks_;
  std::vector<SharedStep> shared_extra_;
  std::vector<SharedBlock> shared_preconditioners_;
};

}  // namespace phase::infrastructure::sfm

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPARSE_LEAST_SQUARES_SOLVER_H_
