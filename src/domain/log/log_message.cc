#include "domain/log/log_message.h"

namespace phase::domain::log {

LogLevel LogMessage::level() const {
  return level_;
}

void LogMessage::set_level(LogLevel level) {
  level_ = level;
}

const std::string& LogMessage::area() const {
  return area_;
}

void LogMessage::set_area(const std::string& area) {
  area_ = area;
}

const std::string& LogMessage::text() const {
  return text_;
}

void LogMessage::set_text(const std::string& text) {
  text_ = text;
}

bool LogMessage::IsValid() const {
  return !area_.empty();
}

}  // namespace phase::domain::log
