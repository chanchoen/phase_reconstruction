#ifndef INFRASTRUCTURE_SFM_VULKAN_LEVENBERG_MARQUARDT_SOLVER_WITH_VULKAN_H_
#define INFRASTRUCTURE_SFM_VULKAN_LEVENBERG_MARQUARDT_SOLVER_WITH_VULKAN_H_

#include <cstddef>
#include <stop_token>
#include <vector>

#include "domain/sfm/optimized_reconstruction.h"
#include "domain/sfm/sfm_reconstruction.h"
#include "infrastructure/sfm/shaders/common/sparse_least_squares_contract.h"
#include "infrastructure/sfm/vulkan/schur_complement_pass_with_vulkan.h"
#include "infrastructure/sfm/vulkan/structure_from_motion_device.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::infrastructure::sfm {

class LeastSquaresState {
 public:
  virtual ~LeastSquaresState() = default;

  virtual const SchurComplementTopology& topology() const = 0;
  virtual void Upload(SchurComplementPassWithVulkan& pass) const = 0;
  virtual double Cost() const = 0;
  virtual void Move(const Eigen::VectorXd& reduced_step,
                    const Eigen::Matrix<double, Eigen::Dynamic, 3>& point_steps,
                    double damping) = 0;
  virtual void Revert() = 0;
  virtual void Write(domain::sfm::SfmReconstruction* reconstruction) const = 0;

 protected:
  LeastSquaresState() = default;
  LeastSquaresState(const LeastSquaresState&) = default;
  LeastSquaresState& operator=(const LeastSquaresState&) = default;
};

class LevenbergMarquardtOptions {
 public:
  double initial_radius() const;
  void set_initial_radius(double initial_radius);
  double max_radius() const;
  void set_max_radius(double max_radius);
  std::size_t max_iteration_count() const;
  void set_max_iteration_count(std::size_t max_iteration_count);
  double huber_scale() const;
  void set_huber_scale(double huber_scale);
  double cost_window_tolerance() const;
  void set_cost_window_tolerance(double cost_window_tolerance);

 private:
  double initial_radius_ = 1e4;
  double max_radius_ = 1e10;
  std::size_t max_iteration_count_ = 0;
  double huber_scale_ = 1.0;
  double cost_window_tolerance_ = 5e-4;
};

class LevenbergMarquardtSolverWithVulkan {
 public:
  static domain::sfm::OptimizedReconstruction Run(
      StructureFromMotionDevice& device, const VulkanLeastSquaresKernelSet& kernels,
      LeastSquaresState& state, const domain::sfm::SfmReconstruction& reconstruction,
      const LevenbergMarquardtOptions& options, std::stop_token stop_token);

  static constexpr double kMinDiagonal_ = PHASE_SFM_MIN_DIAGONAL;

 private:
  struct LinearSystem {
    SchurComplementBlocks blocks;
    Eigen::VectorXd extra_diagonal;
    std::vector<Eigen::MatrixXd> preconditioners;
    float damping = 0.0f;
  };

  struct LinearSolution {
    Eigen::VectorXd step;
    std::size_t iteration_count = 0;
  };

  struct TrustRegion {
    double radius = 0.0;
    double radius_decrease = 0.0;
  };

  static void Minimize(SchurComplementPassWithVulkan& pass, LeastSquaresState& state,
                       const LevenbergMarquardtOptions& options, std::stop_token stop_token,
                       domain::sfm::OptimizedReconstruction* optimized);
  static LinearSystem CalculateLinearSystem(SchurComplementPassWithVulkan& pass, double damping);
  static LinearSolution Solve(SchurComplementPassWithVulkan& pass, const LinearSystem& system);
  static Eigen::VectorXd ApplyPreconditioner(const LinearSystem& system,
                                             const Eigen::VectorXd& input);
  static double CalculatePredictedDecrease(const LinearSystem& system, const Eigen::VectorXd& step,
                                           const SchurBackSubstitution& points);
  static void UpdateRadius(double quality, double max_radius, TrustRegion* region);
  static void ShrinkRadius(TrustRegion* region);
  static bool HasConverged(const std::vector<double>& costs, double tolerance);

  static constexpr double kMinRadius_ = 1e-6;
  static constexpr double kFirstRadiusDecrease_ = 1.0 / 16.0;
  static constexpr double kRadiusGrowth_ = 2.0;
  static constexpr double kRadiusDecreaseShrink_ = 0.5;
  static constexpr double kGoodStepQuality_ = 0.5;
  static constexpr double kPoorStepQuality_ = 1e-3;
  static constexpr std::size_t kMaxRejectionCount_ = 8;
  static constexpr std::size_t kCostWindow_ = 4;
  static constexpr double kLinearTolerance_ = 1e-4;
  static constexpr std::size_t kMaxLinearIterationCount_ = 2000;
};

}  // namespace phase::infrastructure::sfm

#endif  // INFRASTRUCTURE_SFM_VULKAN_LEVENBERG_MARQUARDT_SOLVER_WITH_VULKAN_H_
