#include "apps/cli/cli_options_reader.h"

#include <cmath>
#include <cstddef>
#include <exception>
#include <limits>

namespace phase::apps::cli {

const CliOptions& CliOptionsReading::options() const {
  return options_;
}

CliOptions& CliOptionsReading::options() {
  return options_;
}

const std::string& CliOptionsReading::error() const {
  return error_;
}

void CliOptionsReading::set_error(const std::string& error) {
  error_ = error;
}

CliOptionsReading CliOptionsReader::Run(const std::vector<std::string>& arguments) {
  CliOptionsReading reading;
  if (arguments.empty() || !ReadCommand(arguments[0], &reading.options())) {
    reading.set_error(arguments.empty() ? "" : "unknown command '" + arguments[0] + "'");
    reading.options().set_command(CliCommand::kHelp);
    return reading;
  }
  if (reading.options().command() == CliCommand::kHelp) {
    return reading;
  }
  for (std::size_t index = 1; index < arguments.size(); ++index) {
    const std::string& name = arguments[index];
    if (name == "--no-depth") {
      reading.options().set_estimates_depth(false);
      continue;
    }
    if (name == "--all-frames") {
      reading.options().set_selects_keyframes(false);
      continue;
    }
    if (index + 1 >= arguments.size()) {
      reading.set_error("option " + name + " needs a value");
      return reading;
    }
    std::string error;
    if (!ReadOption(name, arguments[index + 1], &reading.options(), &error)) {
      reading.set_error(error);
      return reading;
    }
    ++index;
  }
  reading.set_error(CheckRequired(reading.options()));
  return reading;
}

bool CliOptionsReader::ReadCommand(const std::string& word, CliOptions* options) {
  if (word == "extract") {
    options->set_command(CliCommand::kExtract);
  } else if (word == "sfm") {
    options->set_command(CliCommand::kSfm);
  } else if (word == "depth") {
    options->set_command(CliCommand::kDepth);
  } else if (word == "train") {
    options->set_command(CliCommand::kTrain);
  } else if (word == "run") {
    options->set_command(CliCommand::kRun);
  } else if (word == "help" || word == "--help" || word == "-h") {
    options->set_command(CliCommand::kHelp);
  } else {
    return false;
  }
  return true;
}

bool CliOptionsReader::ReadOption(const std::string& name, const std::string& value,
                                  CliOptions* options, std::string* error) {
  double number = 0.0;
  if (name == "--video") {
    options->set_video(value);
  } else if (name == "--images") {
    options->set_images(value);
  } else if (name == "--dataset") {
    options->set_dataset(value);
  } else if (name == "--out") {
    options->set_output(value);
  } else if (name == "--model") {
    options->set_model_directory(value);
  } else if (name == "--init") {
    options->set_init_points(value);
  } else if (name == "--fps") {
    if (!ReadNumber(name, value, &number, error) || number < 0.0) {
      *error = "--fps must be 0 (every decoded frame) or more";
      return false;
    }
    options->set_frames_per_second(number);
  } else if (name == "--video-max-long-side") {
    if (!ReadNumber(name, value, &number, error) || number < 0.0 ||
        number > std::numeric_limits<int>::max() || std::trunc(number) != number) {
      *error = "--video-max-long-side must be a non-negative integer (0 uses the 800 px limit)";
      return false;
    }
    options->set_video_max_long_side(static_cast<int>(number));
  } else if (name == "--matcher") {
    if (value == "auto") {
      options->set_matcher(domain::sfm::SfmMatcherChoice::kAuto);
    } else if (value == "sequential") {
      options->set_matcher(domain::sfm::SfmMatcherChoice::kSequential);
    } else if (value == "exhaustive") {
      options->set_matcher(domain::sfm::SfmMatcherChoice::kExhaustive);
    } else {
      *error = "--matcher is auto, sequential or exhaustive";
      return false;
    }
  } else if (name == "--camera") {
    if (value == "simple_radial") {
      options->set_camera_model(domain::sfm::SfmCameraModel::kSimpleRadial);
    } else if (value == "opencv") {
      options->set_camera_model(domain::sfm::SfmCameraModel::kOpencv);
    } else if (value == "pinhole") {
      options->set_camera_model(domain::sfm::SfmCameraModel::kPinhole);
    } else {
      *error = "--camera is simple_radial, opencv or pinhole";
      return false;
    }
  } else if (name == "--point-spacing") {
    if (!ReadNumber(name, value, &number, error) || !(number > 0.0)) {
      *error = "--point-spacing must be above 0 (metres in the SfM scale)";
      return false;
    }
    options->set_point_spacing(static_cast<float>(number));
  } else if (name == "--points") {
    if (!ReadNumber(name, value, &number, error) || number < 0.0 ||
        number > std::numeric_limits<int>::max() || std::trunc(number) != number) {
      *error = "--points must be 0 or more";
      return false;
    }
    options->set_point_budget(static_cast<int>(number));
  } else if (name == "--quality") {
    if (value == "draft") {
      options->set_quality(domain::splat::OptimizationQuality::kDraft);
    } else if (value == "standard") {
      options->set_quality(domain::splat::OptimizationQuality::kStandard);
    } else if (value == "high") {
      options->set_quality(domain::splat::OptimizationQuality::kHigh);
    } else {
      *error = "--quality is draft, standard or high";
      return false;
    }
  } else if (name == "--iterations-per-image") {
    if (!ReadNumber(name, value, &number, error) || number < 1.0 ||
        number > std::numeric_limits<int>::max() || std::trunc(number) != number) {
      *error = "--iterations-per-image must be 1 or more";
      return false;
    }
    options->set_iterations_per_image(static_cast<int>(number));
  } else if (name == "--holdout") {
    if (!ReadNumber(name, value, &number, error) || number < 0.0 || number == 1.0 ||
        number > std::numeric_limits<int>::max() || std::trunc(number) != number) {
      *error = "--holdout is 0 (train on every view) or at least 2 (every k-th view held out)";
      return false;
    }
    options->set_holdout_every_nth(static_cast<int>(number));
  } else {
    *error = "unknown option " + name;
    return false;
  }
  return true;
}

bool CliOptionsReader::ReadNumber(const std::string& name, const std::string& value, double* number,
                                  std::string* error) {
  try {
    std::size_t used = 0;
    *number = std::stod(value, &used);
    if (used != value.size() || !std::isfinite(*number)) {
      throw std::exception();
    }
  } catch (const std::exception&) {
    *error = name + " needs a number, not '" + value + "'";
    return false;
  }
  return true;
}

std::string CliOptionsReader::CheckRequired(const CliOptions& options) {
  if (options.output().empty()) {
    return "--out is required";
  }
  switch (options.command()) {
    case CliCommand::kExtract:
      return options.video().empty() ? "extract needs --video" : "";
    case CliCommand::kSfm:
      return options.images().empty() || !options.video().empty() ? "sfm needs --images only" : "";
    case CliCommand::kDepth:
    case CliCommand::kTrain:
      return options.dataset().empty() ? "this command needs --dataset" : "";
    case CliCommand::kRun:
      return options.video().empty() == options.images().empty()
                 ? "run needs either --video or --images"
                 : "";
    case CliCommand::kHelp:
      break;
  }
  return "";
}

std::string CliOptionsReader::UsageText() {
  return "phase_reconstruction: video -> structure from motion -> dense points -> Gaussian splats\n"
         "\n"
         "Commands:\n"
         "  extract --video FILE --out DIR       keyframes of a video into DIR\n"
         "  sfm     --images DIR --out DIR       camera poses, images and sparse points\n"
         "  depth   --dataset DIR --out FILE.ply dense points from Depth Anything 3 fitted to SfM\n"
         "  train   --dataset DIR --out FILE.ply Gaussian splatting training\n"
         "  run     (--video FILE | --images DIR) --out DIR   every step in order\n"
         "\n"
         "A dataset is an sfm output folder or a sparse reconstruction folder\n"
         "(images/ + sparse/0/ or sparse/).\n"
         "\n"
         "Options:\n"
         "  --fps N                   video frames per second to decode (default 10; 0 = all)\n"
         "  --video-max-long-side N   long side in pixels (default 800; 0 or above 800 uses 800)\n"
         "  --all-frames              keep every decoded frame (no keyframe selection)\n"
         "  --matcher M               auto (sequential) | sequential | exhaustive\n"
         "  --camera C                simple_radial | opencv | pinhole (default simple_radial)\n"
         "  --model DIR               Depth Anything 3 model folder (default: "
         "models/depth_anything\n"
         "                            next to the program; scripts/package_depth_model.py makes "
         "it)\n"
         "  --point-spacing S         dense point spacing in SfM units (default 0.02)\n"
         "  --points N                dense points added to the SfM points at start (default "
         "200000)\n"
         "  --no-depth                train from the SfM points only\n"
         "  --init FILE.ply           train: dense points written by the depth command\n"
         "  --quality Q               draft | standard | high (default standard): at least 3000,\n"
         "                            5000 or 10000 iterations\n"
         "  --iterations-per-image N  iterations for each training image (default 10); the run is\n"
         "                            N times the images, never shorter than the quality's least\n"
         "  --holdout K               hold out every K-th view for PSNR/SSIM (default 8; 0 = "
         "none)\n";
}

}  // namespace phase::apps::cli
