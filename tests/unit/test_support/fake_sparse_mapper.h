#ifndef TEST_UNIT_TEST_SUPPORT_FAKE_SPARSE_MAPPER_H_
#define TEST_UNIT_TEST_SUPPORT_FAKE_SPARSE_MAPPER_H_

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <stop_token>
#include <string>
#include <vector>

#include "core/ports/reconstruction/sparse_mapper.h"

namespace phase::test_support {

class FakeSparseMapper final : public core::ports::SparseMapper {
 public:
  FakeSparseMapper() = default;
  explicit FakeSparseMapper(const domain::sfm::SparseMappingResult& result) : result_(result) {}

  domain::sfm::SparseMappingResult Run(
      const domain::sfm::ViewGraph& view_graph, const std::filesystem::path& model_directory,
      std::shared_ptr<core::ports::ProgressReporter> progress_reporter, std::stop_token) override {
    ++run_count_;
    graph_ = view_graph;
    model_directory_ = model_directory;
    progress_reporter->Report(1.0f);
    domain::sfm::SparseMappingResult result = result_;
    if (result.failure() == domain::sfm::SparseMappingFailure::kNone && !result.is_stopped()) {
      result.reconstruction() = Reconstruction(view_graph);
    }
    return result;
  }

  std::size_t run_count() const { return run_count_; }
  const domain::sfm::ViewGraph& graph() const { return graph_; }
  const std::filesystem::path& model_directory() const { return model_directory_; }
  std::vector<std::string> ImageNames() const {
    std::vector<std::string> names;
    for (const auto& image : graph_.images()) {
      names.push_back(image.name());
    }
    return names;
  }

  std::size_t unregistered = 0;

 private:
  domain::sfm::SfmReconstruction Reconstruction(const domain::sfm::ViewGraph& view_graph) const {
    const std::size_t width = view_graph.cameras().empty() ? 64 : view_graph.cameras()[0].width();
    const std::size_t height = view_graph.cameras().empty() ? 48 : view_graph.cameras()[0].height();
    domain::sfm::SfmReconstruction reconstruction;
    domain::frame::SparseCamera camera;
    camera.set_camera_id(1);
    camera.set_model(domain::frame::SparseCameraModel::kPinhole);
    camera.set_width(width);
    camera.set_height(height);
    camera.set_params(
        {50.0, 50.0, 0.5 * static_cast<double>(width), 0.5 * static_cast<double>(height)});
    reconstruction.cameras().push_back(camera);
    const std::size_t image_count = view_graph.images().size();
    const std::size_t registered = image_count - std::min(unregistered, image_count);
    reconstruction.translations_camera_from_world().setZero(static_cast<Eigen::Index>(image_count),
                                                            3);
    for (std::size_t index = 0; index < image_count; ++index) {
      reconstruction.image_ids().push_back(static_cast<std::uint32_t>(index + 1));
      reconstruction.image_names().push_back(view_graph.images()[index].name());
      reconstruction.image_camera_indices().push_back(0);
      reconstruction.is_registered().push_back(index < registered ? 1 : 0);
      reconstruction.rotations_camera_from_world().push_back(Eigen::Matrix3d::Identity());
      reconstruction.translations_camera_from_world().row(static_cast<Eigen::Index>(index)) =
          Eigen::RowVector3d(0.1 * static_cast<double>(index), 0.0, 4.0);
    }
    reconstruction.point_positions().resize(kPointCount_, 3);
    reconstruction.point_colors().resize(kPointCount_, 3);
    reconstruction.point_errors() = Eigen::VectorXd::Constant(kPointCount_, 0.5);
    std::vector<std::uint32_t> image_indices;
    std::vector<std::uint32_t> track_offsets = {0};
    for (Eigen::Index point = 0; point < kPointCount_; ++point) {
      reconstruction.point_positions().row(point) =
          Eigen::RowVector3d(0.1 * static_cast<double>(point + 1), 0.2, 0.3);
      reconstruction.point_colors().row(point) << 200, 100, 50;
      image_indices.push_back(0);
      image_indices.push_back(image_count > 1 ? 1 : 0);
      track_offsets.push_back(static_cast<std::uint32_t>(image_indices.size()));
    }
    reconstruction.tracks().set_image_indices(image_indices);
    reconstruction.tracks().set_feature_indices(
        std::vector<std::uint32_t>(image_indices.size(), 0));
    reconstruction.tracks().positions().setZero(static_cast<Eigen::Index>(image_indices.size()), 2);
    reconstruction.tracks().set_track_offsets(track_offsets);
    return reconstruction;
  }

  static constexpr Eigen::Index kPointCount_ = 8;

  domain::sfm::SparseMappingResult result_;
  std::size_t run_count_ = 0;
  domain::sfm::ViewGraph graph_;
  std::filesystem::path model_directory_;
};

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_FAKE_SPARSE_MAPPER_H_
