#include "infrastructure/platform/process_output.h"

namespace phase::infrastructure::platform {

int ProcessOutput::exit_code() const {
  return exit_code_;
}

void ProcessOutput::set_exit_code(int exit_code) {
  exit_code_ = exit_code;
}

int ProcessOutput::term_signal() const {
  return term_signal_;
}

void ProcessOutput::set_term_signal(int term_signal) {
  term_signal_ = term_signal;
}

bool ProcessOutput::was_stopped() const {
  return was_stopped_;
}

void ProcessOutput::set_was_stopped(bool was_stopped) {
  was_stopped_ = was_stopped;
}

const std::string& ProcessOutput::standard_output() const {
  return standard_output_;
}

void ProcessOutput::set_standard_output(const std::string& standard_output) {
  standard_output_ = standard_output;
}

bool ProcessOutput::standard_output_truncated() const {
  return standard_output_truncated_;
}

void ProcessOutput::set_standard_output_truncated(bool standard_output_truncated) {
  standard_output_truncated_ = standard_output_truncated;
}

const std::string& ProcessOutput::error_tail() const {
  return error_tail_;
}

void ProcessOutput::set_error_tail(const std::string& error_tail) {
  error_tail_ = error_tail;
}

}  // namespace phase::infrastructure::platform
