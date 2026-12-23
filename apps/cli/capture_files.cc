#include "apps/cli/capture_files.h"

#include <cstddef>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <system_error>
#include <utility>

#include "apps/cli/video_frame_reader.h"
#include "core/io/image/image_file_lister.h"
#include "core/io/image/image_writer.h"
#include "core/io/path/atomic_file_writer.h"
#include "core/io/path/path_text_converter.h"
#include "core/io/path/relative_path_calculator.h"
#include "core/io/path/text_path_converter.h"
#include "core/module/input/stored_image_folder_reader.h"
#include "core/module/input/video_keyframe_flow.h"
#include "domain/frame/rgb_image.h"
#include "domain/frame/view_image_source.h"
#include "infrastructure/progress/progress_reporter_with_stream.h"

namespace phase::apps::cli {

domain::frame::CaptureSet CaptureFiles::Read(const CliOptions& options,
                                             core::cache::ViewImageCache& cache) {
  if (!options.video().empty()) {
    return ReadVideo(options, cache);
  }
  return ReadPhotos(options.images(), domain::frame::SparseModel(), cache);
}

domain::frame::CaptureSet CaptureFiles::ReadRegistered(const std::filesystem::path& directory,
                                                       const domain::frame::SparseModel& model,
                                                       core::cache::ViewImageCache& cache) {
  return ReadPhotos(directory, model, cache);
}

core::module::SfmImages CaptureFiles::Index(const domain::frame::CaptureSet& frames,
                                            std::shared_ptr<core::cache::ViewImageCache> cache) {
  std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>> sources;
  for (std::size_t view_index = 0; view_index < frames.views().size(); ++view_index) {
    const std::string& name = frames.image_names().at(view_index);
    if (!sources.emplace(name, frames.views()[view_index].image().source()).second) {
      throw std::runtime_error("Duplicate image name: " + name);
    }
  }
  core::module::SfmImages images;
  images.set_view_image_cache(std::move(cache));
  images.set_stored_images(sources);
  return images;
}

void CaptureFiles::WriteDatasetImages(const core::module::SfmImages& images,
                                      const std::filesystem::path& directory,
                                      std::vector<std::string>& names) {
  std::filesystem::create_directories(directory);
  for (auto& name : names) {
    const std::string stored_name = name + ".png";
    WriteImage(images, name, directory / core::io::TextPathConverter::Run(stored_name));
    name = stored_name;
  }
}

void CaptureFiles::WriteFrames(const core::module::SfmImages& images,
                               const std::filesystem::path& directory) {
  std::filesystem::create_directories(directory);
  for (const auto& entry : images.stored_images()) {
    WriteImage(images, entry.first, directory / core::io::TextPathConverter::Run(entry.first));
  }
}

std::filesystem::path CaptureFiles::FrameDirectory(const CliOptions& options,
                                                   const std::filesystem::path& directory) {
  return directory / (options.selects_keyframes() ? "keyframes" : "decoded");
}

domain::frame::CaptureSet CaptureFiles::ReadPhotos(const std::filesystem::path& directory,
                                                   const domain::frame::SparseModel& model,
                                                   core::cache::ViewImageCache& cache) {
  const std::vector<std::filesystem::path> paths = ListPhotos(directory, model);
  domain::frame::CaptureSet frames;
  for (const auto& path : paths) {
    const std::optional<std::string> name = core::io::RelativePathCalculator::Run(path, directory);
    if (!name.has_value()) {
      throw std::runtime_error("Invalid image path: " + core::io::PathTextConverter::Run(path));
    }
    frames.image_names().push_back(*name);
  }
  const core::module::StoredImageFolder folder = core::module::StoredImageFolderReader::Run(
      paths, cache,
      std::make_shared<infrastructure::progress::ProgressReporterWithStream>(&std::cout, "images"),
      {});
  if (folder.is_stopped()) {
    throw std::runtime_error("Image loading stopped.");
  }
  if (!folder.failure_path().empty()) {
    throw std::runtime_error("Could not read '" +
                             core::io::PathTextConverter::Run(folder.failure_path()) + "'.");
  }
  frames.SetImageSources(folder.sources());
  return frames;
}

std::vector<std::filesystem::path> CaptureFiles::ListPhotos(
    const std::filesystem::path& directory, const domain::frame::SparseModel& model) {
  std::vector<std::filesystem::path> paths = core::io::ImageFileLister::Run(directory);
  std::set<std::string> nested_names;
  for (const auto& image : model.images()) {
    const std::filesystem::path name = core::io::TextPathConverter::Run(image.name());
    if (name.has_parent_path() &&
        core::io::RelativePathCalculator::Run(directory / name, directory).has_value()) {
      nested_names.insert(image.name());
    }
  }
  for (const auto& nested_name : nested_names) {
    const std::filesystem::path path = directory / core::io::TextPathConverter::Run(nested_name);
    std::error_code error;
    if (std::filesystem::is_regular_file(path, error)) {
      paths.push_back(path);
    }
  }
  if (paths.empty()) {
    throw std::runtime_error("No input images in '" + core::io::PathTextConverter::Run(directory) +
                             "'.");
  }
  return paths;
}

domain::frame::CaptureSet CaptureFiles::ReadVideo(const CliOptions& options,
                                                  core::cache::ViewImageCache& cache) {
  core::module::VideoKeyframeRequest request;
  request.set_video_path(options.video());
  request.set_selects_keyframes(options.selects_keyframes());
  request.decoding().set_frames_per_second(options.frames_per_second());
  request.decoding().set_max_long_side(options.video_max_long_side());
  std::optional<domain::frame::CaptureSet> frames = VideoFrameReader::Run(
      request, cache,
      std::make_shared<infrastructure::progress::ProgressReporterWithStream>(&std::cout, "extract"),
      {});
  if (!frames.has_value()) {
    throw std::runtime_error("Video frame storage stopped.");
  }
  return std::move(*frames);
}

void CaptureFiles::WriteImage(const core::module::SfmImages& images, const std::string& source,
                              const std::filesystem::path& path) {
  const std::shared_ptr<const domain::frame::RgbImage> image =
      core::module::SfmImageReader::Run(images, source);
  if (image == nullptr ||
      !core::io::AtomicFileWriter::Run(path, [&image](const std::filesystem::path& temporary) {
        return core::io::ImageWriter::Run(*image, temporary);
      })) {
    throw std::runtime_error("Could not write '" + core::io::PathTextConverter::Run(path) + "'.");
  }
}

}  // namespace phase::apps::cli
