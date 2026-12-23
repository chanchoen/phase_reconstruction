#include "infrastructure/sfm/sparse_mapper_with_global_positioning.h"

#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>

#include "core/ports/common/null_progress_reporter.h"
#include "test_support/cpu_reference/bundle_adjustment_solver_with_cpu_reference.h"
#include "test_support/cpu_reference/global_positioning_solver_with_cpu_reference.h"
#include "test_support/synthetic_sfm_scene.h"

namespace phase::infrastructure::sfm {

TEST(SparseMapperWithGlobalPositioningTest, NeedsBothSolvers) {
  EXPECT_THROW(SparseMapperWithGlobalPositioning(
                   nullptr, std::make_shared<BundleAdjustmentSolverWithCpuReference>()),
               std::invalid_argument);
  EXPECT_THROW(SparseMapperWithGlobalPositioning(
                   std::make_shared<GlobalPositioningSolverWithCpuReference>(), nullptr),
               std::invalid_argument);
}

TEST(SparseMapperWithGlobalPositioningTest, MapsTheViewGraphWithTheGivenSolvers) {
  SparseMapperWithGlobalPositioning mapper(
      std::make_shared<GlobalPositioningSolverWithCpuReference>(),
      std::make_shared<BundleAdjustmentSolverWithCpuReference>());
  const phase::test_support::SyntheticSfmScene scene =
      phase::test_support::MakeSyntheticSfmScene({});

  const domain::sfm::SparseMappingResult result =
      mapper.Run(scene.graph, {}, std::make_shared<core::ports::NullProgressReporter>(), {});

  EXPECT_EQ(result.failure(), domain::sfm::SparseMappingFailure::kNone);
  EXPECT_EQ(result.input_image_count(), scene.graph.images().size());
  EXPECT_GT(result.reconstruction().RegisteredImageCount(), 0u);
}

}  // namespace phase::infrastructure::sfm
