#include "apps/library/initialize_splats_use_case.h"

#include <gtest/gtest.h>

#include <stdexcept>

#include "core/module/reconstruction/depth_estimation/sparse_point_cloud_merge_calculator.h"
#include "domain/frame/sparse_model.h"

namespace phase::apps::library {

static domain::frame::SparseModel MakeSparseModel(Eigen::Index point_count) {
  domain::frame::SparseModel model;
  model.point_positions() = Eigen::MatrixXf::Random(point_count, 3);
  model.point_colors().setConstant(point_count, 3, 128);
  model.point_errors().setConstant(point_count, 0.5f);
  return model;
}

TEST(InitializeSplatsUseCaseTest, MakesOneGaussianForEverySparsePoint) {
  const InitializedSplats initialized = InitializeSplatsUseCase::Run(
      MakeSparseModel(40), nullptr, 0.0f,
      core::module::SparsePointCloudMergeCalculator::kDefaultPointBudget_);
  EXPECT_EQ(initialized.gaussians().size(), 40);
  EXPECT_TRUE(initialized.gaussians().IsValid());
  EXPECT_FALSE(initialized.dense_point_count().has_value());
}

TEST(InitializeSplatsUseCaseTest, HasNothingToStartFromWithoutSparsePoints) {
  EXPECT_THROW(InitializeSplatsUseCase::Run(
                   domain::frame::SparseModel(), nullptr, 0.0f,
                   core::module::SparsePointCloudMergeCalculator::kDefaultPointBudget_),
               std::runtime_error);
}

}  // namespace phase::apps::library
