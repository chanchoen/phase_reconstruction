#ifndef TESTS_APPS_LIBRARY_POINT_CLOUD_RECONSTRUCTION_TEST_SUPPORT_H_
#define TESTS_APPS_LIBRARY_POINT_CLOUD_RECONSTRUCTION_TEST_SUPPORT_H_

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "phase/decoded_image.h"
#include "phase/image_sequence.h"
#include "phase/reconstruction_observer.h"

namespace phase::test_support {

inline DecodedImage MakeGrayImage(int width, int height) {
  DecodedImage image;
  image.set_width(width);
  image.set_height(height);
  image.pixels().assign(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 3,
                        128);
  return image;
}

inline DecodedImage MakeTexturedImage(int width, int height, std::uint32_t seed) {
  DecodedImage image;
  image.set_width(width);
  image.set_height(height);
  image.pixels().resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 3);
  std::uint32_t state = seed * 2654435761u + 1u;
  for (auto& value : image.pixels()) {
    state = state * 1664525u + 1013904223u;
    value = static_cast<std::uint8_t>(state >> 24);
  }
  return image;
}

class FakeImageSequence final : public ImageSequence {
 public:
  using DecodeFunction = std::function<std::optional<DecodedImage>(std::size_t)>;

  FakeImageSequence(std::vector<std::string> names, DecodeFunction decode)
      : names_(std::move(names)), decode_(std::move(decode)) {}

  std::size_t size() const override { return names_.size(); }
  std::string Name(std::size_t index) const override { return names_[index]; }
  std::optional<DecodedImage> Decode(std::size_t index) const override {
    ++decode_count_;
    return decode_(index);
  }

  std::size_t decode_count() const { return decode_count_.load(); }

 private:
  std::vector<std::string> names_;
  DecodeFunction decode_;
  mutable std::atomic<std::size_t> decode_count_{0};
};

class RecordingObserver final : public ReconstructionObserver {
 public:
  void OnProgress(ReconstructionStage stage, float fraction) override {
    const std::lock_guard<std::mutex> lock(mutex_);
    stages_.push_back(stage);
    fractions_.push_back(fraction);
  }
  void OnUndecodableImages(std::size_t count, std::size_t total) override {
    const std::lock_guard<std::mutex> lock(mutex_);
    undecodable_ = {count, total};
  }
  void OnRegisteredImages(std::size_t count, std::size_t total) override {
    const std::lock_guard<std::mutex> lock(mutex_);
    registered_ = {count, total};
  }

  std::vector<ReconstructionStage> stages() const {
    const std::lock_guard<std::mutex> lock(mutex_);
    return stages_;
  }
  std::vector<float> fractions() const {
    const std::lock_guard<std::mutex> lock(mutex_);
    return fractions_;
  }
  std::pair<std::size_t, std::size_t> undecodable() const {
    const std::lock_guard<std::mutex> lock(mutex_);
    return undecodable_;
  }
  std::pair<std::size_t, std::size_t> registered() const {
    const std::lock_guard<std::mutex> lock(mutex_);
    return registered_;
  }

 private:
  mutable std::mutex mutex_;
  std::vector<ReconstructionStage> stages_;
  std::vector<float> fractions_;
  std::pair<std::size_t, std::size_t> undecodable_ = {0, 0};
  std::pair<std::size_t, std::size_t> registered_ = {0, 0};
};

}  // namespace phase::test_support

#endif  // TESTS_APPS_LIBRARY_POINT_CLOUD_RECONSTRUCTION_TEST_SUPPORT_H_
