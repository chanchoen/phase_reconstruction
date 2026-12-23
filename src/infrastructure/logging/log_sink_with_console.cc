#include "infrastructure/logging/log_sink_with_console.h"

#include <iostream>

namespace phase::infrastructure::logging {

void LogSinkWithConsole::Write(const domain::log::LogMessage& message) {
  const std::lock_guard<std::mutex> lock(mutex_);
  const bool is_problem = message.level() == domain::log::LogLevel::kWarning ||
                          message.level() == domain::log::LogLevel::kError;
  std::ostream& stream = is_problem ? std::cerr : std::cout;
  stream << message.text() << '\n';
  stream.flush();
}

std::ostream& LogSinkWithConsole::StatusStream() {
  return std::cerr;
}

}  // namespace phase::infrastructure::logging
