#ifndef INFRASTRUCTURE_LOGGING_LOG_SINK_WITH_CONSOLE_H_
#define INFRASTRUCTURE_LOGGING_LOG_SINK_WITH_CONSOLE_H_

#include <mutex>
#include <ostream>

#include "core/ports/common/log_sink.h"

namespace phase::infrastructure::logging {

class LogSinkWithConsole final : public core::ports::LogSink {
 public:
  void Write(const domain::log::LogMessage& message) override;

  static std::ostream& StatusStream();

 private:
  std::mutex mutex_;
};

}  // namespace phase::infrastructure::logging

#endif  // INFRASTRUCTURE_LOGGING_LOG_SINK_WITH_CONSOLE_H_
