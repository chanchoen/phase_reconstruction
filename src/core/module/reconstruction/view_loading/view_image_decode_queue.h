#ifndef CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_VIEW_IMAGE_DECODE_QUEUE_H_
#define CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_VIEW_IMAGE_DECODE_QUEUE_H_

#include <atomic>
#include <cstddef>
#include <stop_token>
#include <thread>
#include <vector>

#include "core/module/reconstruction/view_loading/optimization_view_loading_options.h"
#include "core/module/reconstruction/view_loading/view_image_loading_state.h"
#include "core/ports/common/progress_reporter.h"

namespace phase::core::module {

class ViewImageDecodeQueue {
 public:
  static void Run(const OptimizationViewLoadingOptions& options,
                  ports::ProgressReporter& progress_reporter, std::stop_token stop_token,
                  ViewImageLoadingState* state);

 private:
  struct DecodeJob {
    const std::vector<ViewImagePlan>* plans = nullptr;
    std::vector<ViewImageOutcome>* outcomes = nullptr;
    const OptimizationViewLoadingOptions* options = nullptr;
    std::stop_token stop_token;
    ports::ProgressReporter* progress_reporter = nullptr;
    std::thread::id reporting_thread;
    std::atomic<std::size_t> finished_count{0};
    std::size_t reported_count = 0;
  };

  static void DecodeViewAt(DecodeJob* job, std::size_t index);
  static int DecodeThreadCount(std::size_t image_count);

  static constexpr int kMaxDecodeThreads_ = 8;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_VIEW_IMAGE_DECODE_QUEUE_H_
