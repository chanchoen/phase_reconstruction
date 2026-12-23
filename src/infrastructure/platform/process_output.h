#ifndef INFRASTRUCTURE_PLATFORM_PROCESS_OUTPUT_H_
#define INFRASTRUCTURE_PLATFORM_PROCESS_OUTPUT_H_

#include <string>

namespace phase::infrastructure::platform {

class ProcessOutput {
 public:
  int exit_code() const;
  void set_exit_code(int exit_code);
  int term_signal() const;
  void set_term_signal(int term_signal);
  bool was_stopped() const;
  void set_was_stopped(bool was_stopped);
  const std::string& standard_output() const;
  void set_standard_output(const std::string& standard_output);
  bool standard_output_truncated() const;
  void set_standard_output_truncated(bool standard_output_truncated);
  const std::string& error_tail() const;
  void set_error_tail(const std::string& error_tail);

 private:
  int exit_code_ = -1;
  int term_signal_ = 0;
  bool was_stopped_ = false;
  std::string standard_output_;
  bool standard_output_truncated_ = false;
  std::string error_tail_;
};

}  // namespace phase::infrastructure::platform

#endif  // INFRASTRUCTURE_PLATFORM_PROCESS_OUTPUT_H_
