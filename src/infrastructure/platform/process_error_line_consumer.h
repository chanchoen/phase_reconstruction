#ifndef INFRASTRUCTURE_PLATFORM_PROCESS_ERROR_LINE_CONSUMER_H_
#define INFRASTRUCTURE_PLATFORM_PROCESS_ERROR_LINE_CONSUMER_H_

#include <string_view>

namespace phase::infrastructure::platform {

class ProcessErrorLineConsumer {
 public:
  virtual ~ProcessErrorLineConsumer() = default;

  virtual void Consume(std::string_view line) = 0;

 protected:
  ProcessErrorLineConsumer() = default;
  ProcessErrorLineConsumer(const ProcessErrorLineConsumer&) = default;
  ProcessErrorLineConsumer& operator=(const ProcessErrorLineConsumer&) = default;
};

}  // namespace phase::infrastructure::platform

#endif  // INFRASTRUCTURE_PLATFORM_PROCESS_ERROR_LINE_CONSUMER_H_
