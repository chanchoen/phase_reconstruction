#include "core/module/reconstruction/view_loading/view_image_decode_queue.h"

#include <algorithm>

#include "wrapped_external/tbb_include.h"

#include "core/module/reconstruction/view_loading/view_image_decoder.h"

namespace phase::core::module {

void ViewImageDecodeQueue::Run(const OptimizationViewLoadingOptions& options,
                               ports::ProgressReporter& progress_reporter,
                               std::stop_token stop_token, ViewImageLoadingState* state) {
  state->outcomes() = std::vector<ViewImageOutcome>(state->plans().size());
  DecodeJob job;
  job.plans = &state->plans();
  job.outcomes = &state->outcomes();
  job.options = &options;
  job.stop_token = stop_token;
  job.progress_reporter = &progress_reporter;
  job.reporting_thread = std::this_thread::get_id();
  tbb::task_arena arena(DecodeThreadCount(state->plans().size()));
  arena.execute([&job] {
    tbb::parallel_for(
        tbb::blocked_range<std::size_t>(0, job.plans->size(), 1),
        [&job](const tbb::blocked_range<std::size_t>& indices) {
          for (std::size_t index = indices.begin(); index < indices.end(); ++index) {
            DecodeViewAt(&job, index);
          }
        },
        tbb::simple_partitioner());
  });
  if (job.reported_count < state->plans().size()) {
    progress_reporter.Report(1.0f);
  }
}

void ViewImageDecodeQueue::DecodeViewAt(DecodeJob* job, std::size_t index) {
  const ViewImagePlan& plan = (*job->plans)[index];
  if (!plan.skip_reason().has_value() && !job->stop_token.stop_requested()) {
    (*job->outcomes)[index] = ViewImageDecoder::Run(plan, *job->options);
  }
  const std::size_t finished = job->finished_count.fetch_add(1) + 1;
  if (std::this_thread::get_id() != job->reporting_thread || finished <= job->reported_count) {
    return;
  }
  job->reported_count = finished;
  job->progress_reporter->ReportSteps(finished, job->plans->size());
}

int ViewImageDecodeQueue::DecodeThreadCount(std::size_t image_count) {
  const int count =
      std::min(std::max(1, tbb::this_task_arena::max_concurrency()), kMaxDecodeThreads_);
  return static_cast<int>(std::max<std::size_t>(
      1, std::min<std::size_t>(static_cast<std::size_t>(count), image_count)));
}

}  // namespace phase::core::module
