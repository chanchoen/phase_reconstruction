#include "core/module/reconstruction/training/iteration_stop.h"

namespace phase::core::module {

SceneOptimizationStop IterationStop::stop() const {
  return stop_;
}

void IterationStop::set_stop(SceneOptimizationStop stop) {
  stop_ = stop;
}

const std::string& IterationStop::message() const {
  return message_;
}

void IterationStop::set_message(const std::string& message) {
  message_ = message;
}

const std::string& IterationStop::unrecovered_message() const {
  return unrecovered_message_;
}

void IterationStop::set_unrecovered_message(const std::string& unrecovered_message) {
  unrecovered_message_ = unrecovered_message;
}

int IterationStop::iteration() const {
  return iteration_;
}

void IterationStop::set_iteration(int iteration) {
  iteration_ = iteration;
}

}  // namespace phase::core::module
