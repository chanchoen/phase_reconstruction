#include "core/module/reconstruction/pose_solve/global_sparse_mapping_flow.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <memory>
#include <stop_token>

#include "core/io/pose_model/pose_model_binary_reader.h"
#include "core/ports/common/null_progress_reporter.h"
#include "test_support/cpu_reference/bundle_adjustment_solver_with_cpu_reference.h"
#include "test_support/cpu_reference/global_positioning_solver_with_cpu_reference.h"
#include "test_support/recording_progress_reporter.h"
#include "test_support/scoped_temp_directory.h"
#include "test_support/synthetic_sfm_scene.h"

namespace phase::core::module {

using test_support::ScopedTempDirectory;

static test_support::SyntheticSfmScene Scene() {
  test_support::SyntheticSfmSceneOptions options;
  options.radial_distortion = 0.03;
  test_support::SyntheticSfmScene scene = test_support::MakeSyntheticSfmScene(options);
  scene.graph.cameras()[0].params()[0] = 620.0;
  scene.graph.cameras()[0].params()[3] = 0.0;
  return scene;
}

static Eigen::Vector3d Center(const domain::sfm::SfmReconstruction& reconstruction,
                              std::size_t image) {
  return -reconstruction.rotations_camera_from_world()[image].transpose() *
         reconstruction.translations_camera_from_world()
             .row(static_cast<Eigen::Index>(image))
             .transpose();
}

static domain::sfm::SparseMappingResult Map(const domain::sfm::ViewGraph& graph,
                                            const std::filesystem::path& model_directory,
                                            std::stop_token stop_token) {
  infrastructure::sfm::GlobalPositioningSolverWithCpuReference positioning;
  infrastructure::sfm::BundleAdjustmentSolverWithCpuReference adjustment;
  return GlobalSparseMappingFlow::Run(positioning, adjustment, graph, model_directory,
                                      std::make_shared<ports::NullProgressReporter>(), stop_token);
}

TEST(GlobalSparseMappingFlowTest, RecoversPosesFocalLengthAndWritesTheModel) {
  const ScopedTempDirectory directory;
  const test_support::SyntheticSfmScene scene = Scene();

  const domain::sfm::SparseMappingResult result = Map(scene.graph, directory.path() / "sparse", {});

  ASSERT_EQ(result.failure(), domain::sfm::SparseMappingFailure::kNone);
  EXPECT_EQ(result.input_image_count(), 8u);
  const domain::sfm::SfmReconstruction& reconstruction = result.reconstruction();
  EXPECT_EQ(reconstruction.RegisteredImageCount(), 8u);
  EXPECT_EQ(reconstruction.PointCount(), 60u);
  ASSERT_EQ(reconstruction.point_errors().size(), 60);
  EXPECT_LT(reconstruction.point_errors().maxCoeff(), 0.01);
  EXPECT_NEAR(reconstruction.cameras()[0].params()[0], 500.0, 0.05);
  EXPECT_NEAR(reconstruction.cameras()[0].params()[3], 0.03, 1e-4);
  const double scale = 1.0 / (Center(reconstruction, 0) - Center(reconstruction, 7)).norm();
  const Eigen::Vector3d true_first =
      -scene.rotations_camera_from_world[0].transpose() * scene.translations_camera_from_world[0];
  const Eigen::Vector3d true_last =
      -scene.rotations_camera_from_world[7].transpose() * scene.translations_camera_from_world[7];
  const Eigen::Vector3d true_middle =
      -scene.rotations_camera_from_world[3].transpose() * scene.translations_camera_from_world[3];
  EXPECT_NEAR(scale * (Center(reconstruction, 0) - Center(reconstruction, 3)).norm(),
              (true_first - true_middle).norm() / (true_first - true_last).norm(), 1e-4);
  EXPECT_FALSE(result.stage_seconds().empty());
  const std::optional<io::ParsedPoseModel> model =
      io::PoseModelBinaryReader::Run(directory.path() / "sparse");
  ASSERT_TRUE(model.has_value());
  EXPECT_EQ(model->images().size(), 8u);
  EXPECT_EQ(model->points().size(), 60u);
}

TEST(GlobalSparseMappingFlowTest, MapsTheSameGraphAgainWithANewRun) {
  const test_support::SyntheticSfmScene scene = Scene();

  const domain::sfm::SparseMappingResult first = Map(scene.graph, {}, {});
  const domain::sfm::SparseMappingResult second = Map(scene.graph, {}, {});

  ASSERT_EQ(first.failure(), domain::sfm::SparseMappingFailure::kNone);
  ASSERT_EQ(second.failure(), domain::sfm::SparseMappingFailure::kNone);
  EXPECT_EQ(first.reconstruction().PointCount(), second.reconstruction().PointCount());
  EXPECT_EQ(first.stage_seconds().size(), second.stage_seconds().size());
}

TEST(GlobalSparseMappingFlowTest, FailsWhenNoImagesAreConnected) {
  test_support::SyntheticSfmScene scene = Scene();
  for (auto& pair : scene.graph.pairs()) {
    pair.matches().conservativeResize(10, 2);
  }

  const domain::sfm::SparseMappingResult result = Map(scene.graph, {}, {});

  EXPECT_EQ(result.failure(), domain::sfm::SparseMappingFailure::kNoConnectedImages);
}

TEST(GlobalSparseMappingFlowTest, StopsWhenAsked) {
  std::stop_source stop;
  stop.request_stop();

  const domain::sfm::SparseMappingResult result = Map(Scene().graph, {}, stop.get_token());

  EXPECT_TRUE(result.is_stopped());
  EXPECT_EQ(result.failure(), domain::sfm::SparseMappingFailure::kNone);
}

}  // namespace phase::core::module
