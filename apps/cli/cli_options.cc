#include "apps/cli/cli_options.h"

namespace phase::apps::cli {

CliCommand CliOptions::command() const {
  return command_;
}

void CliOptions::set_command(CliCommand command) {
  command_ = command;
}

const std::filesystem::path& CliOptions::video() const {
  return video_;
}

void CliOptions::set_video(const std::filesystem::path& video) {
  video_ = video;
}

const std::filesystem::path& CliOptions::images() const {
  return images_;
}

void CliOptions::set_images(const std::filesystem::path& images) {
  images_ = images;
}

const std::filesystem::path& CliOptions::dataset() const {
  return dataset_;
}

void CliOptions::set_dataset(const std::filesystem::path& dataset) {
  dataset_ = dataset;
}

const std::filesystem::path& CliOptions::output() const {
  return output_;
}

void CliOptions::set_output(const std::filesystem::path& output) {
  output_ = output;
}

const std::filesystem::path& CliOptions::model_directory() const {
  return model_directory_;
}

void CliOptions::set_model_directory(const std::filesystem::path& model_directory) {
  model_directory_ = model_directory;
}

const std::filesystem::path& CliOptions::init_points() const {
  return init_points_;
}

void CliOptions::set_init_points(const std::filesystem::path& init_points) {
  init_points_ = init_points;
}

double CliOptions::frames_per_second() const {
  return frames_per_second_;
}

void CliOptions::set_frames_per_second(double frames_per_second) {
  frames_per_second_ = frames_per_second;
}

int CliOptions::video_max_long_side() const {
  return video_max_long_side_;
}

void CliOptions::set_video_max_long_side(int video_max_long_side) {
  video_max_long_side_ = video_max_long_side;
}

bool CliOptions::selects_keyframes() const {
  return selects_keyframes_;
}

void CliOptions::set_selects_keyframes(bool selects_keyframes) {
  selects_keyframes_ = selects_keyframes;
}

domain::sfm::SfmMatcherChoice CliOptions::matcher() const {
  return matcher_;
}

void CliOptions::set_matcher(domain::sfm::SfmMatcherChoice matcher) {
  matcher_ = matcher;
}

domain::sfm::SfmCameraModel CliOptions::camera_model() const {
  return camera_model_;
}

void CliOptions::set_camera_model(domain::sfm::SfmCameraModel camera_model) {
  camera_model_ = camera_model;
}

float CliOptions::point_spacing() const {
  return point_spacing_;
}

void CliOptions::set_point_spacing(float point_spacing) {
  point_spacing_ = point_spacing;
}

int CliOptions::point_budget() const {
  return point_budget_;
}

void CliOptions::set_point_budget(int point_budget) {
  point_budget_ = point_budget;
}

bool CliOptions::estimates_depth() const {
  return estimates_depth_;
}

void CliOptions::set_estimates_depth(bool estimates_depth) {
  estimates_depth_ = estimates_depth;
}

domain::splat::OptimizationQuality CliOptions::quality() const {
  return quality_;
}

void CliOptions::set_quality(domain::splat::OptimizationQuality quality) {
  quality_ = quality;
}

int CliOptions::iterations_per_image() const {
  return iterations_per_image_;
}

void CliOptions::set_iterations_per_image(int iterations_per_image) {
  iterations_per_image_ = iterations_per_image;
}

int CliOptions::holdout_every_nth() const {
  return holdout_every_nth_;
}

void CliOptions::set_holdout_every_nth(int holdout_every_nth) {
  holdout_every_nth_ = holdout_every_nth;
}

}  // namespace phase::apps::cli
