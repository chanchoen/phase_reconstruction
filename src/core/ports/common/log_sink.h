#ifndef CORE_PORTS_COMMON_LOG_SINK_H_
#define CORE_PORTS_COMMON_LOG_SINK_H_

#include "domain/log/log_message.h"

namespace phase::core::ports {

class LogSink {
 public:
  virtual ~LogSink() = default;

  virtual void Write(const domain::log::LogMessage& message) = 0;

 protected:
  LogSink() = default;
  LogSink(const LogSink&) = default;
  LogSink& operator=(const LogSink&) = default;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_COMMON_LOG_SINK_H_
