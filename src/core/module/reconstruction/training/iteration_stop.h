#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_ITERATION_STOP_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_ITERATION_STOP_H_

#include <string>

#include "core/module/reconstruction/training/scene_optimization_result.h"

namespace phase::core::module {

class IterationStop {
 public:
  SceneOptimizationStop stop() const;
  void set_stop(SceneOptimizationStop stop);
  const std::string& message() const;
  void set_message(const std::string& message);
  const std::string& unrecovered_message() const;
  void set_unrecovered_message(const std::string& unrecovered_message);
  int iteration() const;
  void set_iteration(int iteration);

 private:
  SceneOptimizationStop stop_ = SceneOptimizationStop::kResourceExhausted;
  std::string message_;
  std::string unrecovered_message_;
  int iteration_ = 0;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_ITERATION_STOP_H_
