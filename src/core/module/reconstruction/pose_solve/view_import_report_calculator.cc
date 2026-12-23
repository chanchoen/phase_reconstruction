#include "core/module/reconstruction/pose_solve/view_import_report_calculator.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <locale>
#include <map>
#include <optional>
#include <sstream>
#include <tuple>
#include <utility>
#include <vector>

#include "core/geometry/image/undistorted_pinhole_intrinsics_calculator.h"
#include "core/io/pose_model/distorted_camera_converter.h"
#include "core/io/pose_model/pinhole_camera_converter.h"
#include "core/io/pose_model/sparse_camera_model_name_converter.h"

namespace phase::core::module {

ViewImageSkipReason ViewImportSkipGroup::reason() const {
  return reason_;
}

void ViewImportSkipGroup::set_reason(ViewImageSkipReason reason) {
  reason_ = reason;
}

const std::string& ViewImportSkipGroup::camera_model() const {
  return camera_model_;
}

void ViewImportSkipGroup::set_camera_model(const std::string& camera_model) {
  camera_model_ = camera_model;
}

std::size_t ViewImportSkipGroup::count() const {
  return count_;
}

void ViewImportSkipGroup::set_count(std::size_t count) {
  count_ = count;
}

const std::string& ViewImportSkipGroup::example() const {
  return example_;
}

void ViewImportSkipGroup::set_example(const std::string& example) {
  example_ = example;
}

std::size_t ViewImportReport::image_count() const {
  return image_count_;
}

void ViewImportReport::set_image_count(std::size_t image_count) {
  image_count_ = image_count;
}

std::size_t ViewImportReport::camera_count() const {
  return camera_count_;
}

void ViewImportReport::set_camera_count(std::size_t camera_count) {
  camera_count_ = camera_count;
}

std::size_t ViewImportReport::skipped_camera_count() const {
  return skipped_camera_count_;
}

void ViewImportReport::set_skipped_camera_count(std::size_t skipped_camera_count) {
  skipped_camera_count_ = skipped_camera_count;
}

std::size_t ViewImportReport::loaded() const {
  return loaded_;
}

void ViewImportReport::set_loaded(std::size_t loaded) {
  loaded_ = loaded;
}

const std::vector<ViewImportSkipGroup>& ViewImportReport::skipped() const {
  return skipped_;
}

std::vector<ViewImportSkipGroup>& ViewImportReport::skipped() {
  return skipped_;
}

void ViewImportReport::set_skipped(const std::vector<ViewImportSkipGroup>& skipped) {
  skipped_ = skipped;
}

const std::string& ViewImportReport::message() const {
  return message_;
}

void ViewImportReport::set_message(const std::string& message) {
  message_ = message;
}

bool ViewImportReport::is_empty() const {
  return is_empty_;
}

void ViewImportReport::set_is_empty(bool is_empty) {
  is_empty_ = is_empty;
}

bool ViewImportReport::is_partial() const {
  return is_partial_;
}

void ViewImportReport::set_is_partial(bool is_partial) {
  is_partial_ = is_partial;
}

ViewImportReport ViewImportReportCalculator::Run(const domain::frame::SparseModel& model,
                                                 const ViewLoadingResult* loaded) {
  ViewImportReport report;
  report.set_image_count(model.images().size() + model.skipped_images().size());
  report.set_camera_count(model.cameras().size());
  report.set_skipped_camera_count(model.skipped_camera_ids().size());

  SkipGroups groups;
  for (const auto& image : model.skipped_images()) {
    AddSkip(model, ViewImageSkipReason::kUnsupportedCameraModel, image.camera_id(), image.name(),
            &groups);
  }
  if (loaded != nullptr) {
    report.set_loaded(loaded->views().size());
    for (const auto& skipped : loaded->skipped_images()) {
      AddSkip(model, skipped.reason(), skipped.camera_id(), skipped.name(), &groups);
    }
  } else {
    std::map<std::uint32_t, bool> is_undistortable;
    for (const auto& image : model.images()) {
      const std::map<std::uint32_t, domain::frame::SparseCamera>::const_iterator camera =
          model.cameras().find(image.camera_id());
      if (camera == model.cameras().end()) {
        AddSkip(model, ViewImageSkipReason::kUnsupportedCameraModel, image.camera_id(),
                image.name(), &groups);
      } else if (!io::PinholeCameraConverter::Run(camera->second, image).has_value()) {
        const std::optional<domain::frame::DistortedCamera> distorted =
            io::DistortedCameraConverter::Run(camera->second, image);
        if (distorted.has_value() && !is_undistortable.contains(image.camera_id())) {
          is_undistortable[image.camera_id()] =
              geometry::UndistortedPinholeIntrinsicsCalculator::Run(*distorted).has_value();
        }
        if (!io::DistortedCameraConverter::IsDistorted(camera->second) || !distorted.has_value()) {
          AddSkip(model, ViewImageSkipReason::kInvalidCamera, image.camera_id(), image.name(),
                  &groups);
        } else if (!is_undistortable.at(image.camera_id())) {
          AddSkip(model, ViewImageSkipReason::kUndistortionFailed, image.camera_id(), image.name(),
                  &groups);
        } else {
          report.set_loaded(report.loaded() + 1);
        }
      } else {
        report.set_loaded(report.loaded() + 1);
      }
    }
  }
  for (auto& entry : groups) {
    report.skipped().push_back(std::move(entry.second));
  }
  std::stable_sort(report.skipped().begin(), report.skipped().end(),
                   [](const ViewImportSkipGroup& left, const ViewImportSkipGroup& right) {
                     return std::make_tuple(right.count(), left.reason(), left.camera_model()) <
                            std::make_tuple(left.count(), right.reason(), right.camera_model());
                   });

  report.set_is_empty(report.loaded() == 0);
  report.set_is_partial(report.loaded() > 0 && !report.skipped().empty());
  if (report.image_count() == 0) {
    report.set_message(report.camera_count() == 0 && report.skipped_camera_count() == 0
                           ? "The pose model has no cameras and no registered images."
                           : "The pose model has no registered images.");
    return report;
  }
  if (report.skipped().empty()) {
    return report;
  }
  std::string causes;
  for (const auto& group : report.skipped()) {
    if (!causes.empty()) {
      causes += "; ";
    }
    causes += Cause(model, group);
  }
  causes[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(causes[0])));
  report.set_message(causes + ". Loaded " + std::to_string(report.loaded()) + " of " +
                     std::to_string(report.image_count()) + " registered images.");
  return report;
}

void ViewImportReportCalculator::AddSkip(const domain::frame::SparseModel& model,
                                         ViewImageSkipReason reason, std::uint32_t camera_id,
                                         const std::string& name, SkipGroups* groups) {
  const std::string camera_model = CameraModelName(model, camera_id);
  ViewImportSkipGroup& group = (*groups)[{reason, camera_model}];
  if (group.count() == 0) {
    group.set_reason(reason);
    group.set_camera_model(camera_model);
    group.set_example(name);
  }
  group.set_count(group.count() + 1);
}

std::string ViewImportReportCalculator::CameraModelName(const domain::frame::SparseModel& model,
                                                        std::uint32_t camera_id) {
  const std::map<std::uint32_t, domain::frame::SparseCamera>::const_iterator camera =
      model.cameras().find(camera_id);
  if (camera != model.cameras().end()) {
    return io::SparseCameraModelNameConverter::Run(static_cast<int>(camera->second.model()));
  }
  const std::map<std::uint32_t, std::string>& skipped_camera_models = model.skipped_camera_models();
  const std::map<std::uint32_t, std::string>::const_iterator skipped =
      skipped_camera_models.find(camera_id);
  return skipped != skipped_camera_models.end() ? skipped->second : std::string();
}

std::string ViewImportReportCalculator::Cause(const domain::frame::SparseModel& model,
                                              const ViewImportSkipGroup& group) {
  const bool one = group.count() == 1;
  const std::string images = Images(group.count());
  const std::string example = " (e.g. '" + group.example() + "')";
  const std::string camera_model = group.camera_model().empty() ? "unknown" : group.camera_model();
  switch (group.reason()) {
    case ViewImageSkipReason::kUnsupportedCameraModel:
      return images + (one ? " uses " : " use ") + camera_model +
             " cameras, which this build cannot convert to pinhole cameras; undistort the "
             "images first";
    case ViewImageSkipReason::kDistortedCamera:
      return images + (one ? " uses " : " use ") + camera_model + " cameras with lens distortion" +
             DistortionText(model, group.camera_model()) +
             ", and undistortion is off; set Undistort to auto to resample them to pinhole "
             "images";
    case ViewImageSkipReason::kInvalidCamera:
      return images + (one ? " has an invalid " : " have an invalid ") + camera_model +
             " camera or pose" + example;
    case ViewImageSkipReason::kInvalidName:
      return images + (one ? " has a name that points" : " have names that point") +
             " outside the image folder" + example;
    case ViewImageSkipReason::kMissingFile:
      return images + (one ? " is missing from the capture" : " are missing from the capture") +
             example;
    case ViewImageSkipReason::kUnreadableFile:
      return images +
             (one ? " is not a readable PNG or JPEG file" : " are not readable PNG or JPEG files") +
             example;
    case ViewImageSkipReason::kSizeMismatch:
      return images +
             (one ? " differs in size from its pose model camera"
                  : " differ in size from their pose model camera") +
             example;
    case ViewImageSkipReason::kUndistortionFailed:
      return images + (one ? " uses " : " use ") + camera_model +
             " cameras whose lens model cannot be undistorted to a pinhole image (principal point "
             "outside the image, or distortion that folds over)" +
             example;
  }
  return images + " could not be loaded" + example;
}

std::string ViewImportReportCalculator::DistortionText(const domain::frame::SparseModel& model,
                                                       const std::string& model_name) {
  for (const auto& entry : model.cameras()) {
    const domain::frame::SparseCamera& camera = entry.second;
    if (io::SparseCameraModelNameConverter::Run(static_cast<int>(camera.model())) != model_name ||
        !io::DistortedCameraConverter::IsDistorted(camera)) {
      continue;
    }
    std::size_t first = kFirstDistortionParameter_;
    std::vector<std::string> names;
    switch (camera.model()) {
      case domain::frame::SparseCameraModel::kSimpleRadial:
      case domain::frame::SparseCameraModel::kSimpleRadialFisheye:
        first = 3;
        names = {"k"};
        break;
      case domain::frame::SparseCameraModel::kRadial:
      case domain::frame::SparseCameraModel::kRadialFisheye:
        first = 3;
        names = {"k1", "k2"};
        break;
      case domain::frame::SparseCameraModel::kOpencv:
        names = {"k1", "k2", "p1", "p2"};
        break;
      case domain::frame::SparseCameraModel::kFullOpencv:
        names = {"k1", "k2", "p1", "p2", "k3", "k4", "k5", "k6"};
        break;
      case domain::frame::SparseCameraModel::kOpencvFisheye:
        names = {"k1", "k2", "k3", "k4"};
        break;
      default:
        return std::string();
    }
    const std::vector<double>& params = camera.params();
    std::size_t largest = first;
    for (std::size_t index = first; index < params.size(); ++index) {
      if (std::abs(params[index]) > std::abs(params[largest])) {
        largest = index;
      }
    }
    if (largest >= params.size() || largest - first >= names.size()) {
      return std::string();
    }
    std::ostringstream text;
    text.imbue(std::locale::classic());
    text.precision(3);
    text << " (" << names[largest - first] << " " << params[largest] << ")";
    return text.str();
  }
  return std::string();
}

std::string ViewImportReportCalculator::Images(std::size_t count) {
  return std::to_string(count) + (count == 1 ? " image" : " images");
}

}  // namespace phase::core::module
