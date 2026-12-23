#ifndef DOMAIN_CAPABILITY_CAPABILITY_PROBE_H_
#define DOMAIN_CAPABILITY_CAPABILITY_PROBE_H_

#include <string>
#include <vector>

namespace phase::domain::capability {

enum class CapabilityState { kAvailable, kNeedsSetup };

class CapabilityProbe {
 public:
  static constexpr const char* kSam3_ = "sam3";
  static constexpr const char* kRelationModel_ = "relation_model";
  static constexpr const char* kLlamaRuntime_ = "llama_runtime";
  static constexpr const char* kFfmpeg_ = "ffmpeg";

  const std::string& id() const;
  void set_id(const std::string& id);
  CapabilityState state() const;
  void set_state(CapabilityState state);
  const std::string& location() const;
  void set_location(const std::string& location);
  const std::vector<std::string>& missing() const;
  std::vector<std::string>& missing();
  void set_missing(const std::vector<std::string>& missing);
  const std::string& version() const;
  void set_version(const std::string& version);
  const std::string& reason_code() const;
  void set_reason_code(const std::string& reason_code);
  const std::string& detail() const;
  void set_detail(const std::string& detail);

 private:
  std::string id_;
  CapabilityState state_ = CapabilityState::kAvailable;
  std::string location_;
  std::vector<std::string> missing_;
  std::string version_;
  std::string reason_code_;
  std::string detail_;
};

}  // namespace phase::domain::capability

#endif  // DOMAIN_CAPABILITY_CAPABILITY_PROBE_H_
