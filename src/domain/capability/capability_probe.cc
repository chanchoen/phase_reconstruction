#include "domain/capability/capability_probe.h"

namespace phase::domain::capability {

const std::string& CapabilityProbe::id() const {
  return id_;
}

void CapabilityProbe::set_id(const std::string& id) {
  id_ = id;
}

CapabilityState CapabilityProbe::state() const {
  return state_;
}

void CapabilityProbe::set_state(CapabilityState state) {
  state_ = state;
}

const std::string& CapabilityProbe::location() const {
  return location_;
}

void CapabilityProbe::set_location(const std::string& location) {
  location_ = location;
}

const std::vector<std::string>& CapabilityProbe::missing() const {
  return missing_;
}

std::vector<std::string>& CapabilityProbe::missing() {
  return missing_;
}

void CapabilityProbe::set_missing(const std::vector<std::string>& missing) {
  missing_ = missing;
}

const std::string& CapabilityProbe::version() const {
  return version_;
}

void CapabilityProbe::set_version(const std::string& version) {
  version_ = version;
}

const std::string& CapabilityProbe::reason_code() const {
  return reason_code_;
}

void CapabilityProbe::set_reason_code(const std::string& reason_code) {
  reason_code_ = reason_code;
}

const std::string& CapabilityProbe::detail() const {
  return detail_;
}

void CapabilityProbe::set_detail(const std::string& detail) {
  detail_ = detail;
}

}  // namespace phase::domain::capability
