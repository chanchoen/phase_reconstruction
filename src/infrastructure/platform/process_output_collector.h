#ifndef INFRASTRUCTURE_PLATFORM_PROCESS_OUTPUT_COLLECTOR_H_
#define INFRASTRUCTURE_PLATFORM_PROCESS_OUTPUT_COLLECTOR_H_

#include <cstddef>
#include <deque>
#include <string>
#include <string_view>

#include "infrastructure/platform/process_error_line_consumer.h"
#include "infrastructure/platform/process_output.h"

namespace phase::infrastructure::platform {

class ProcessOutputCollector {
 public:
  explicit ProcessOutputCollector(ProcessErrorLineConsumer* error_line_consumer);

  void AppendOutputBytes(std::string_view bytes);
  void AppendErrorBytes(std::string_view bytes);
  ProcessOutput Finish(const ProcessOutput& exit_status, bool was_stopped);

  static constexpr std::size_t kErrorTailLineCount_ = 20;
  static constexpr std::size_t kMaxStandardOutputBytes_ = std::size_t{64} << 20;
  static constexpr std::size_t kMaxErrorLineBytes_ = std::size_t{1} << 16;

 private:
  void EmitErrorLine();
  std::string JoinErrorTail() const;

  ProcessErrorLineConsumer* error_line_consumer_ = nullptr;
  ProcessOutput output_;
  std::string partial_error_line_;
  std::deque<std::string> error_tail_lines_;
};

}  // namespace phase::infrastructure::platform

#endif  // INFRASTRUCTURE_PLATFORM_PROCESS_OUTPUT_COLLECTOR_H_
