#ifndef DOMAIN_LOG_LOG_MESSAGE_H_
#define DOMAIN_LOG_LOG_MESSAGE_H_

#include <string>

namespace phase::domain::log {

enum class LogLevel { kDebug, kInfo, kWarning, kError };

class LogMessage {
 public:
  LogLevel level() const;
  void set_level(LogLevel level);
  const std::string& area() const;
  void set_area(const std::string& area);
  const std::string& text() const;
  void set_text(const std::string& text);

  bool IsValid() const;

 private:
  LogLevel level_ = LogLevel::kInfo;
  std::string area_;
  std::string text_;
};

}  // namespace phase::domain::log

#endif  // DOMAIN_LOG_LOG_MESSAGE_H_
