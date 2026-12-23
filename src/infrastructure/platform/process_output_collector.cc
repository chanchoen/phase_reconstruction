#include "infrastructure/platform/process_output_collector.h"

#include <algorithm>
#include <utility>

namespace phase::infrastructure::platform {

ProcessOutputCollector::ProcessOutputCollector(ProcessErrorLineConsumer* error_line_consumer)
    : error_line_consumer_(error_line_consumer) {}

void ProcessOutputCollector::AppendOutputBytes(std::string_view bytes) {
  const std::size_t room = kMaxStandardOutputBytes_ - output_.standard_output().size();
  if (bytes.size() > room) {
    output_.set_standard_output_truncated(true);
  }
  output_.set_standard_output(output_.standard_output() +
                              std::string(bytes.substr(0, std::min(room, bytes.size()))));
}

void ProcessOutputCollector::AppendErrorBytes(std::string_view bytes) {
  for (const auto& character : bytes) {
    if (character == '\n' || character == '\r') {
      if (!partial_error_line_.empty()) {
        EmitErrorLine();
      }
      continue;
    }
    partial_error_line_.push_back(character);
    if (partial_error_line_.size() >= kMaxErrorLineBytes_) {
      EmitErrorLine();
    }
  }
}

ProcessOutput ProcessOutputCollector::Finish(const ProcessOutput& exit_status, bool was_stopped) {
  output_.set_exit_code(exit_status.exit_code());
  output_.set_term_signal(exit_status.term_signal());
  output_.set_was_stopped(was_stopped);
  if (!partial_error_line_.empty()) {
    EmitErrorLine();
  }
  output_.set_error_tail(JoinErrorTail());
  return std::move(output_);
}

void ProcessOutputCollector::EmitErrorLine() {
  if (error_line_consumer_ != nullptr) {
    error_line_consumer_->Consume(partial_error_line_);
  }
  error_tail_lines_.push_back(std::move(partial_error_line_));
  partial_error_line_.clear();
  if (error_tail_lines_.size() > kErrorTailLineCount_) {
    error_tail_lines_.pop_front();
  }
}

std::string ProcessOutputCollector::JoinErrorTail() const {
  std::string joined;
  for (const auto& line : error_tail_lines_) {
    if (!joined.empty()) {
      joined.push_back('\n');
    }
    joined += line;
  }
  return joined;
}

}  // namespace phase::infrastructure::platform
