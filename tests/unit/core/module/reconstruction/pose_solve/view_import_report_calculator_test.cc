#include "core/module/reconstruction/pose_solve/view_import_report_calculator.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>

#include "domain/frame/sparse_model.h"

namespace phase::core::module {

static domain::frame::SparseCamera Camera(std::uint32_t id, domain::frame::SparseCameraModel model,
                                          std::vector<double> params) {
  domain::frame::SparseCamera camera;
  camera.set_camera_id(id);
  camera.set_model(model);
  camera.set_width(64);
  camera.set_height(48);
  camera.params() = std::move(params);
  return camera;
}

static domain::frame::SparseImage Image(std::uint32_t id, std::uint32_t camera_id,
                                        std::string name) {
  domain::frame::SparseImage image;
  image.set_image_id(id);
  image.set_camera_id(camera_id);
  image.set_name(name);
  return image;
}

static SkippedViewImage Skipped(const std::string& name, ViewImageSkipReason reason,
                                std::uint32_t camera_id) {
  SkippedViewImage skipped;
  skipped.set_name(name);
  skipped.set_reason(reason);
  skipped.set_camera_id(camera_id);
  return skipped;
}

TEST(ViewImportReportCalculator, NamesTheCameraModelTheReaderDroppedBeforeTheCounts) {
  domain::frame::SparseModel model;
  for (std::uint32_t id = 1; id <= 795; ++id) {
    model.skipped_images().push_back(Image(id, 7, "DSC" + std::to_string(id) + ".JPG"));
    model.skipped_image_ids().push_back(id);
  }
  model.set_skipped_camera_ids({7});
  model.set_skipped_camera_models({{7, "THIN_PRISM_FISHEYE"}});
  const ViewLoadingResult loaded;
  const ViewImportReport report = ViewImportReportCalculator::Run(model, &loaded);
  EXPECT_TRUE(report.is_empty());
  EXPECT_FALSE(report.is_partial());
  EXPECT_EQ(report.image_count(), 795u);
  EXPECT_EQ(report.camera_count(), 0u);
  EXPECT_EQ(report.skipped_camera_count(), 1u);
  ASSERT_EQ(report.skipped().size(), 1u);
  EXPECT_EQ(report.skipped()[0].reason(), ViewImageSkipReason::kUnsupportedCameraModel);
  EXPECT_EQ(report.skipped()[0].camera_model(), "THIN_PRISM_FISHEYE");
  EXPECT_EQ(report.skipped()[0].count(), 795u);
  EXPECT_EQ(report.skipped()[0].example(), "DSC1.JPG");
  EXPECT_EQ(report.message(),
            "795 images use THIN_PRISM_FISHEYE cameras, which this build cannot convert to pinhole "
            "cameras; undistort the images first. Loaded 0 of 795 "
            "registered images.");
}

TEST(ViewImportReportCalculator, ADistortedCameraIsUsableUnlessUndistortionIsOff) {
  domain::frame::SparseModel model;
  model.cameras().emplace(1, Camera(1, domain::frame::SparseCameraModel::kOpencv,
                                    {50.0, 50.0, 32.0, 24.0, 0.067, -0.01, 0.0, 0.0}));
  for (std::uint32_t id = 1; id <= 3; ++id) {
    model.images().push_back(Image(id, 1, "frame_" + std::to_string(id) + ".jpg"));
  }
  const ViewImportReport model_only = ViewImportReportCalculator::Run(model, nullptr);
  EXPECT_FALSE(model_only.is_empty());
  EXPECT_EQ(model_only.loaded(), 3u);
  EXPECT_TRUE(model_only.message().empty()) << model_only.message();

  ViewLoadingResult loaded;
  for (std::uint32_t id = 1; id <= 3; ++id) {
    loaded.skipped_images().push_back(
        Skipped("frame_" + std::to_string(id) + ".jpg", ViewImageSkipReason::kDistortedCamera, 1));
  }
  const ViewImportReport report = ViewImportReportCalculator::Run(model, &loaded);
  EXPECT_TRUE(report.is_empty());
  ASSERT_EQ(report.skipped().size(), 1u);
  EXPECT_EQ(report.skipped()[0].reason(), ViewImageSkipReason::kDistortedCamera);
  EXPECT_EQ(report.skipped()[0].camera_model(), "OPENCV");
  EXPECT_EQ(
      report.message().rfind("3 images use OPENCV cameras with lens distortion (k1 0.067)", 0), 0u)
      << report.message();
  EXPECT_NE(report.message().find("undistortion is off"), std::string::npos) << report.message();
  EXPECT_NE(report.message().find("Loaded 0 of 3 registered images."), std::string::npos);
}

TEST(ViewImportReportCalculator, APartialLoadIsReportedByCauseLargestGroupFirst) {
  domain::frame::SparseModel model;
  model.cameras().emplace(
      1, Camera(1, domain::frame::SparseCameraModel::kPinhole, {50.0, 50.0, 32.0, 24.0}));
  for (std::uint32_t id = 1; id <= 6; ++id) {
    model.images().push_back(Image(id, 1, "f" + std::to_string(id) + ".png"));
  }
  ViewLoadingResult loaded;
  loaded.views().resize(3);
  loaded.image_names() = {"f1.png", "f2.png", "f3.png"};
  loaded.skipped_images() = {Skipped("f4.png", ViewImageSkipReason::kSizeMismatch, 1),
                             Skipped("f5.png", ViewImageSkipReason::kMissingFile, 1),
                             Skipped("f6.png", ViewImageSkipReason::kMissingFile, 1)};
  const ViewImportReport report = ViewImportReportCalculator::Run(model, &loaded);
  EXPECT_FALSE(report.is_empty());
  EXPECT_TRUE(report.is_partial());
  EXPECT_EQ(report.loaded(), 3u);
  ASSERT_EQ(report.skipped().size(), 2u);
  EXPECT_EQ(report.skipped()[0].reason(), ViewImageSkipReason::kMissingFile);
  EXPECT_EQ(report.skipped()[0].count(), 2u);
  EXPECT_EQ(report.skipped()[0].example(), "f5.png");
  EXPECT_EQ(report.skipped()[0].camera_model(), "PINHOLE");
  EXPECT_EQ(report.skipped()[1].reason(), ViewImageSkipReason::kSizeMismatch);
  EXPECT_EQ(report.message(),
            "2 images are missing from the capture (e.g. 'f5.png'); 1 image differs in size "
            "from its pose model camera (e.g. 'f4.png'). Loaded 3 of 6 registered images.");
}

TEST(ViewImportReportCalculator, ACompleteLoadHasNoMessageAndAnEmptyModelSaysSo) {
  domain::frame::SparseModel model;
  model.cameras().emplace(
      1, Camera(1, domain::frame::SparseCameraModel::kPinhole, {50.0, 50.0, 32.0, 24.0}));
  model.images().push_back(Image(1, 1, "a.png"));
  ViewLoadingResult loaded;
  loaded.views().resize(1);
  const ViewImportReport complete = ViewImportReportCalculator::Run(model, &loaded);
  EXPECT_FALSE(complete.is_empty());
  EXPECT_FALSE(complete.is_partial());
  EXPECT_TRUE(complete.message().empty());

  const ViewImportReport empty =
      ViewImportReportCalculator::Run(domain::frame::SparseModel(), nullptr);
  EXPECT_TRUE(empty.is_empty());
  EXPECT_EQ(empty.message(), "The pose model has no cameras and no registered images.");
}

}  // namespace phase::core::module
