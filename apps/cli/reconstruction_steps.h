#ifndef APPS_CLI_RECONSTRUCTION_STEPS_H_
#define APPS_CLI_RECONSTRUCTION_STEPS_H_

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "apps/cli/cli_options.h"
#include "core/cache/view_image_cache.h"
#include "core/module/reconstruction/view_loading/view_loading_result.h"
#include "domain/frame/point_set.h"
#include "domain/frame/sparse_model.h"
#include "domain/geometry/point_cloud.h"
#include "domain/sfm/sfm_reconstruction.h"
#include "domain/splat/gaussian_set.h"

namespace phase::apps::cli {

// Camera poses, sparse points and the loaded (undistorted) views of one dataset.
class SolvedDataset {
 public:
  const std::shared_ptr<domain::frame::SparseModel>& model() const;
  void set_model(std::shared_ptr<domain::frame::SparseModel> model);
  const core::module::ViewLoadingResult& loaded() const;
  core::module::ViewLoadingResult& loaded();
  const Eigen::Matrix3f& aligned_from_input() const;
  void set_aligned_from_input(const Eigen::Matrix3f& rotation);

 private:
  std::shared_ptr<domain::frame::SparseModel> model_;
  core::module::ViewLoadingResult loaded_;
  Eigen::Matrix3f aligned_from_input_ = Eigen::Matrix3f::Identity();
};

class TrainedSplats {
 public:
  const domain::splat::GaussianSet& gaussians() const;
  void set_gaussians(const domain::splat::GaussianSet& gaussians);
  std::size_t holdout_view_count() const;
  void set_holdout_view_count(std::size_t holdout_view_count);
  double holdout_psnr() const;
  void set_holdout_psnr(double holdout_psnr);
  double holdout_ssim() const;
  void set_holdout_ssim(double holdout_ssim);

 private:
  domain::splat::GaussianSet gaussians_;
  std::size_t holdout_view_count_ = 0;
  double holdout_psnr_ = 0.0;
  double holdout_ssim_ = 0.0;
};

// The steps of phase_reconstruction, in the order and with the settings the private engine's
// steps use (Video input, Pose Solve, Estimate Depth, Initialize Splats, Optimize Gaussians).
// Each step throws std::runtime_error with a message for the user when it cannot finish.
class ReconstructionSteps {
 public:
  static SolvedDataset SolvePoses(const CliOptions& options, const std::filesystem::path& directory,
                                  std::shared_ptr<core::cache::ViewImageCache> cache);
  static SolvedDataset ReadDataset(const std::filesystem::path& dataset,
                                   std::shared_ptr<core::cache::ViewImageCache> cache);
  static std::shared_ptr<const domain::frame::PointSet> EstimateDepth(
      const CliOptions& options, const SolvedDataset& dataset,
      std::shared_ptr<core::cache::ViewImageCache> cache);
  static domain::splat::GaussianSet InitializeSplats(const CliOptions& options,
                                                     const SolvedDataset& dataset,
                                                     const domain::geometry::PointCloud* dense,
                                                     float spacing);
  static TrainedSplats OptimizeGaussians(const CliOptions& options,
                                         const domain::splat::GaussianSet& initial,
                                         const SolvedDataset& dataset,
                                         std::shared_ptr<core::cache::ViewImageCache> cache);
  static void WriteSplats(const domain::splat::GaussianSet& gaussians,
                          const std::filesystem::path& path);
  static std::shared_ptr<domain::geometry::PointCloud> ReadDensePoints(
      const std::filesystem::path& path, const SolvedDataset& dataset);

  // Where the sfm command writes the folder of the images its model refers to.
  static constexpr const char* kImageRootFile_ = "image_root.txt";

 private:
  static void MatchSolvedModel(const domain::frame::SparseModel& model,
                               domain::sfm::SfmReconstruction* tracks);
  static std::filesystem::path DepthModelDirectory(const CliOptions& options);
  static std::filesystem::path FindImages(const std::filesystem::path& dataset,
                                          const std::filesystem::path& sparse);
};

}  // namespace phase::apps::cli

#endif  // APPS_CLI_RECONSTRUCTION_STEPS_H_
