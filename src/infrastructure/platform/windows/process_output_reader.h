#ifndef INFRASTRUCTURE_PLATFORM_WINDOWS_PROCESS_OUTPUT_READER_H_
#define INFRASTRUCTURE_PLATFORM_WINDOWS_PROCESS_OUTPUT_READER_H_

#include <cstddef>
#include <exception>
#include <filesystem>
#include <stop_token>
#include <string>
#include <thread>
#include <vector>

#include "infrastructure/platform/process_error_line_consumer.h"
#include "infrastructure/platform/process_output.h"
#include "infrastructure/platform/process_output_collector.h"

namespace phase::infrastructure::platform::windows {

class ProcessOutputReader {
 public:
  static ProcessOutput Run(const std::filesystem::path& executable,
                           const std::vector<std::string>& arguments,
                           ProcessErrorLineConsumer* error_line_consumer = nullptr,
                           std::stop_token stop_token = {});

  static constexpr std::size_t kErrorTailLineCount_ = ProcessOutputCollector::kErrorTailLineCount_;
  static constexpr std::size_t kMaxStandardOutputBytes_ =
      ProcessOutputCollector::kMaxStandardOutputBytes_;

 private:
  struct ChildHandles {
    void* output_read = nullptr;
    void* output_write = nullptr;
    void* error_read = nullptr;
    void* error_write = nullptr;
    void* input = nullptr;
  };

  explicit ProcessOutputReader(ProcessErrorLineConsumer* error_line_consumer);

  static ChildHandles CreateHandles(const std::string& program);
  static bool OpenHandles(ChildHandles* handles);
  static void* Spawn(const std::filesystem::path& executable, std::wstring* command_line,
                     ChildHandles* handles, const std::string& program);
  static unsigned long StartWithHandles(const std::filesystem::path& executable,
                                        std::wstring* command_line, const ChildHandles& handles,
                                        void** process);
  ProcessOutput ReadUntilExit(void* process, ChildHandles* handles, std::stop_token stop_token);
  void ReadOutputUntilClosed(void* output_handle);
  void ReadErrorUntilClosed(void* error_handle);
  static void StopOutputThread(std::thread* output_thread);
  static ProcessOutput Reap(void* process);
  static void Terminate(void* process);
  static void CloseHandleIfOpen(void** handle);
  static void CloseChildHandles(ChildHandles* handles);
  static void CloseReadHandles(ChildHandles* handles);
  static std::string SystemErrorText(unsigned long error_code);

  static constexpr std::size_t kReadChunkBytes_ = std::size_t{1} << 16;
  static constexpr unsigned long kCancelRetryMilliseconds_ = 50;
  static constexpr unsigned long kAttributeCount_ = 1;
  static constexpr std::size_t kInheritedHandleCount_ = 3;
  static constexpr unsigned int kTerminatedExitCode_ = 1;

  ProcessOutputCollector collector_;
  std::exception_ptr output_failure_;
};

}  // namespace phase::infrastructure::platform::windows

#endif  // INFRASTRUCTURE_PLATFORM_WINDOWS_PROCESS_OUTPUT_READER_H_
