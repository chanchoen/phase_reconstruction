#include "apps/cli/capture_files.h"

#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "apps/library/video_frame_reader.h"
#include "core/io/image/image_file_lister.h"
#include "core/io/image/image_writer.h"
#include "core/io/path/atomic_file_writer.h"
#include "core/io/path/path_text_converter.h"
#include "core/io/path/relative_path_calculator.h"
#include "core/io/path/text_path_converter.h"
#include "core/module/input/stored_image_folder_reader.h"
#include "infrastructure/progress/progress_reporter_with_stream.h"

namespace phase::apps::cli {
namespace {

domain::frame::CaptureSet ReadPhotos(const std::filesystem::path& directory,
                                     const domain::frame::SparseModel& model,
                                     core::cache::ViewImageCache& cache) {
  auto paths = core::io::ImageFileLister::Run(directory);
  // Append only nested files referenced by poses, after the naturally sorted top-level photos.
  std::set<std::string> nested;
  for (const auto& image : model.images()) {
    const auto name = core::io::TextPathConverter::Run(image.name());
    if (name.has_parent_path() &&
        core::io::RelativePathCalculator::Run(directory / name, directory).has_value()) {
      nested.insert(image.name());
    }
  }
  for (const auto& name : nested) {
    const auto path = directory / core::io::TextPathConverter::Run(name);
    std::error_code error;
    if (std::filesystem::is_regular_file(path, error)) {
      paths.push_back(path);
    }
  }
  if (paths.empty()) {
    throw std::runtime_error("No input images in '" + core::io::PathTextConverter::Run(directory) +
                             "'.");
  }
  domain::frame::CaptureSet frames;
  for (const auto& path : paths) {
    const auto name = core::io::RelativePathCalculator::Run(path, directory);
    if (!name) {
      throw std::runtime_error("Invalid image path: " + core::io::PathTextConverter::Run(path));
    }
    frames.image_names().push_back(*name);
  }
  auto folder = core::module::StoredImageFolderReader::Run(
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

domain::frame::CaptureSet ReadVideo(const CliOptions& options, core::cache::ViewImageCache& cache) {
  core::module::VideoKeyframeRequest request;
  request.set_video_path(options.video());
  request.set_selects_keyframes(options.selects_keyframes());
  request.decoding().set_frames_per_second(options.frames_per_second());
  request.decoding().set_max_long_side(options.video_max_long_side());
  auto frames = library::VideoFrameReader::Run(
      request, cache,
      std::make_shared<infrastructure::progress::ProgressReporterWithStream>(&std::cout, "extract"),
      {});
  if (!frames) {
    throw std::runtime_error("Video frame storage stopped.");
  }
  return std::move(*frames);
}

void WriteImage(const core::module::SfmImages& images, const std::string& source,
                const std::filesystem::path& path) {
  const auto image = core::module::SfmImageReader::Run(images, source);
  if (!image || !core::io::AtomicFileWriter::Run(path, [&image](const auto& temporary) {
        return core::io::ImageWriter::Run(*image, temporary);
      })) {
    throw std::runtime_error("Could not write '" + core::io::PathTextConverter::Run(path) + "'.");
  }
}

}  // namespace

domain::frame::CaptureSet CaptureFiles::Read(const CliOptions& options,
                                             core::cache::ViewImageCache& cache) {
  if (!options.video().empty()) {
    return ReadVideo(options, cache);
  }
  return ReadPhotos(options.images(), {}, cache);
}

domain::frame::CaptureSet CaptureFiles::ReadRegistered(const std::filesystem::path& directory,
                                                       const domain::frame::SparseModel& model,
                                                       core::cache::ViewImageCache& cache) {
  return ReadPhotos(directory, model, cache);
}

core::module::SfmImages CaptureFiles::Index(const domain::frame::CaptureSet& frames,
                                            std::shared_ptr<core::cache::ViewImageCache> cache) {
  std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>> sources;
  for (std::size_t i = 0; i < frames.views().size(); ++i) {
    const auto& name = frames.image_names().at(i);
    if (!sources.emplace(name, frames.views()[i].image().source()).second) {
      throw std::runtime_error("Duplicate image name: " + name);
    }
  }
  core::module::SfmImages images;
  images.set_view_image_cache(std::move(cache));
  images.set_stored_images(sources);
  return images;
}

void CaptureFiles::WriteFrames(const core::module::SfmImages& images,
                               const std::filesystem::path& directory) {
  std::filesystem::create_directories(directory);
  for (const auto& entry : images.stored_images()) {
    WriteImage(images, entry.first, directory / core::io::TextPathConverter::Run(entry.first));
  }
}

void CaptureFiles::WriteDatasetImages(const core::module::SfmImages& images,
                                      const std::filesystem::path& directory,
                                      std::vector<std::string>& names) {
  std::filesystem::create_directories(directory);
  for (auto& name : names) {
    // Keep the full name to distinguish inputs such as view.jpg and view.png.
    const std::string stored_name = name + ".png";
    WriteImage(images, name, directory / core::io::TextPathConverter::Run(stored_name));
    name = stored_name;
  }
}

std::filesystem::path CaptureFiles::FrameDirectory(const CliOptions& options,
                                                   const std::filesystem::path& directory) {
  return directory / (options.selects_keyframes() ? "keyframes" : "decoded");
}

}  // namespace phase::apps::cli
