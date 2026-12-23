#ifndef INFRASTRUCTURE_PLATFORM_POSIX_PROCESS_OUTPUT_READER_H_
#define INFRASTRUCTURE_PLATFORM_POSIX_PROCESS_OUTPUT_READER_H_

#include <sys/types.h>

#include <array>
#include <cstddef>
#include <filesystem>
#include <optional>
#include <stop_token>
#include <string>
#include <vector>

#include "infrastructure/platform/process_error_line_consumer.h"
#include "infrastructure/platform/process_output.h"
#include "infrastructure/platform/process_output_collector.h"

namespace phase::infrastructure::platform::posix {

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
  struct ChildPipes {
    std::array<int, 2> output = {-1, -1};
    std::array<int, 2> error = {-1, -1};
  };

  static ChildPipes CreatePipes(const std::filesystem::path& executable);
  static std::optional<std::array<int, 2>> CreatePipe();
  static pid_t Spawn(const std::filesystem::path& executable,
                     const std::vector<std::string>& arguments, ChildPipes* pipes);
  static int SpawnWithPipes(const std::string& program, std::vector<char*>* argument_vector,
                            const ChildPipes& pipes, pid_t* process);
  static ProcessOutput ReadUntilExit(pid_t process, ChildPipes* pipes,
                                     ProcessErrorLineConsumer* error_line_consumer,
                                     std::stop_token stop_token);
  static void ReadUntilClosed(int output_descriptor, int error_descriptor,
                              ProcessOutputCollector* collector);
  static bool ReadReadyDescriptor(int output_descriptor, int* descriptor, std::string* buffer,
                                  ProcessOutputCollector* collector);
  static ProcessOutput Reap(pid_t process);
  static void KillGroup(pid_t process);
  static void CloseDescriptor(int* descriptor);
  static void ClosePipe(std::array<int, 2>* descriptors);
  static void CloseReadEnds(ChildPipes* pipes);

  static constexpr std::size_t kReadChunkBytes_ = std::size_t{1} << 16;
  static constexpr std::size_t kReadEnd_ = 0;
  static constexpr std::size_t kWriteEnd_ = 1;
  static constexpr const char* kNullDevice_ = "/dev/null";
};

}  // namespace phase::infrastructure::platform::posix

#endif  // INFRASTRUCTURE_PLATFORM_POSIX_PROCESS_OUTPUT_READER_H_
