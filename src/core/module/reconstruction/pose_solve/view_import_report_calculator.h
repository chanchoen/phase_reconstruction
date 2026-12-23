#ifndef CORE_MODULE_RECONSTRUCTION_POSE_SOLVE_VIEW_IMPORT_REPORT_CALCULATOR_H_
#define CORE_MODULE_RECONSTRUCTION_POSE_SOLVE_VIEW_IMPORT_REPORT_CALCULATOR_H_

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "core/module/reconstruction/view_loading/optimization_view_loader_with_sparse_model.h"
#include "domain/frame/sparse_model.h"

namespace phase::core::module {

class ViewImportSkipGroup {
 public:
  ViewImageSkipReason reason() const;
  void set_reason(ViewImageSkipReason reason);
  const std::string& camera_model() const;
  void set_camera_model(const std::string& camera_model);
  std::size_t count() const;
  void set_count(std::size_t count);
  const std::string& example() const;
  void set_example(const std::string& example);

 private:
  ViewImageSkipReason reason_ = ViewImageSkipReason::kMissingFile;
  std::string camera_model_;
  std::size_t count_ = 0;
  std::string example_;
};

class ViewImportReport {
 public:
  std::size_t image_count() const;
  void set_image_count(std::size_t image_count);
  std::size_t camera_count() const;
  void set_camera_count(std::size_t camera_count);
  std::size_t skipped_camera_count() const;
  void set_skipped_camera_count(std::size_t skipped_camera_count);
  std::size_t loaded() const;
  void set_loaded(std::size_t loaded);
  const std::vector<ViewImportSkipGroup>& skipped() const;
  std::vector<ViewImportSkipGroup>& skipped();
  void set_skipped(const std::vector<ViewImportSkipGroup>& skipped);
  const std::string& message() const;
  void set_message(const std::string& message);
  bool is_empty() const;
  void set_is_empty(bool is_empty);
  bool is_partial() const;
  void set_is_partial(bool is_partial);

 private:
  std::size_t image_count_ = 0;
  std::size_t camera_count_ = 0;
  std::size_t skipped_camera_count_ = 0;
  std::size_t loaded_ = 0;
  std::vector<ViewImportSkipGroup> skipped_;
  std::string message_;
  bool is_empty_ = false;
  bool is_partial_ = false;
};

class ViewImportReportCalculator {
 public:
  static ViewImportReport Run(const domain::frame::SparseModel& model,
                              const ViewLoadingResult* loaded);

 private:
  using SkipGroups = std::map<std::pair<ViewImageSkipReason, std::string>, ViewImportSkipGroup>;

  static void AddSkip(const domain::frame::SparseModel& model, ViewImageSkipReason reason,
                      std::uint32_t camera_id, const std::string& name, SkipGroups* groups);
  static std::string CameraModelName(const domain::frame::SparseModel& model,
                                     std::uint32_t camera_id);
  static std::string Cause(const domain::frame::SparseModel& model,
                           const ViewImportSkipGroup& group);
  static std::string DistortionText(const domain::frame::SparseModel& model,
                                    const std::string& model_name);
  static std::string Images(std::size_t count);
  static constexpr std::size_t kFirstDistortionParameter_ = 4;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_POSE_SOLVE_VIEW_IMPORT_REPORT_CALCULATOR_H_
