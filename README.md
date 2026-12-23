# Phase Reconstruction — 3D Gaussian Splatting with C++ and Vulkan

Turn a video or a folder of photographs into a 3D Gaussian scene with C++ and Vulkan.
Run the [CLI](#use) or [link the libraries](#use-as-a-library) to recover cameras, fuse depth
and train splats. The output is a standard 3DGS PLY.

| [Garden · watch MP4](docs/assets/garden.mp4) | [Kitchen · watch MP4](docs/assets/kitchen.mp4) |
|:---:|:---:|
| [![Garden camera orbit rendered from trained Gaussians](docs/assets/garden.webp)](docs/assets/garden.mp4) | [![Kitchen camera orbit rendered from trained Gaussians](docs/assets/kitchen.webp)](docs/assets/kitchen.mp4) |
| 185 outdoor photos · [Photo vs render](docs/assets/garden-comparison.jpg) | 279 indoor photos · [Photo vs render](docs/assets/kitchen-comparison.jpg) |

Each 25-second video follows a reconstruction from its input photos through sparse points,
depth fusion and a new camera orbit. The final frames compare held-out photographs with
renders from the same viewpoints. All novel views come from the exported Gaussian PLY.

[Build](#build) · [Run](#use) · [C++ integration](#use-as-a-library) · [Reproduce the benchmarks](docs/benchmark.md)

## From Reconstruction to Simulation

Phase Reconstruction is the open-source reconstruction
component of [PhaseTransition](https://chanchoen.github.io/PhaseTransition/),
a desktop application that turns real-world captures into
interactive, simulation-ready 3D environments.

- Semantic 3D Scene Graph
- Object and relationship inference
- Physics-based interaction
- Robot and sensor simulation
- USD export for NVIDIA Isaac Sim

[Watch Demo](https://chanchoen.github.io/PhaseTransition/) |
[Download PhaseTransition](https://github.com/chanchoen/PhaseTransition/releases/latest)

## Performance

### From photographs to splats

Full [Mip-NeRF 360](https://jonbarron.info/mipnerf360/) scenes on a **GeForce RTX 4070 Laptop GPU
(8 GB)**, Ryzen 9 7945HX and Windows 11. Each value is the median of three Release runs.
Phase registered all 464 photos across the two scenes. Each run estimates poses, fits depth
and trains for 5,000 steps with the Standard preset.

<!-- pipeline -->
| Scene | Registered | View size | Poses (s) | Depth (s) | Train (s) | Total (s) | PSNR (dB) | SSIM |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|
| Garden | 185 / 185 | 800 × 518 | 36.6 | 21.0 | 40.2 | **105.7** | 27.69 | 0.859 |
| Kitchen | 279 / 279 | 800 × 534 | 47.9 | 30.9 | 36.9 | **119.4** | 31.02 | 0.938 |
<!-- /pipeline -->

**Total** covers process startup through PLY export and exit. **Poses** includes image input,
feature extraction, matching, pose solving, view preparation and dataset export. Depth and
training time cover their respective computations. The remaining time includes initialization,
evaluation and file I/O. Each column uses its own median, so the stages may not sum to the total.

<!-- poses -->
| Scene | SfM (s) | Sparse points | Observations | Median error (px) | Depth points | Gaussians |
|:---|---:|---:|---:|---:|---:|---:|
| Garden | 8.52 | 52,306 | 387,331 | 0.243 | 1,022,663 | 749,992 |
| Kitchen | 19.33 | 135,574 | 1,116,106 | 0.161 | 1,995,207 | 545,680 |
<!-- /poses -->

SfM time sums the solver's feature, matching, verification, mapping and color stages.
Reprojection error is measured on the stored images. Point counts describe the reconstruction
and depend on sampling and filtering.

<picture>
  <source media="(prefers-color-scheme: light)" srcset="docs/assets/performance-light.svg">
  <img src="docs/assets/performance.svg" alt="Garden and Kitchen benchmark with median stage times, total time, PSNR, SSIM, Gaussian counts, peak memory and PLY size">
</picture>

The benchmark sets aside every eighth registered image in filename order before depth fitting
and optimization. The regular CLI splits at training time. All photos contribute to camera
estimation and sparse points. Each run averages PSNR and SSIM over the held-out views
(24 for Garden and 35 for Kitchen). See the [method, memory and timing ranges](docs/benchmark.md)
and the individual runs for [Garden](benchmarks/results/garden.json) and [Kitchen](benchmarks/results/kitchen.json).

### Published results for context

**Pose recovery.** On Garden, [3DGS-Pipeline](https://github.com/ShrikanthX/3DGS-Pipeline)
reports 101,578 sparse points with COLMAP, 62,830 with GLOMAP and 29,595 with FastMap.
That study uses DISK and LightGlue on an RTX 3070. Its total time includes training.
Phase uses SIFT and sequential matching at an 800 px long side. The different feature
pipelines limit what one can infer from point counts.

**Gaussian training.** The [gsplat authors](https://github.com/nerfstudio-project/gsplat/blob/main/docs/source/tests/eval.rst)
report these per-scene measurements on a TITAN RTX at 7,000 and 30,000 steps.

<!-- published -->
| gsplat | Steps | Train (s) | PSNR (dB) | SSIM | Train GB | Gaussians |
|:---|---:|---:|---:|---:|---:|---:|
| Garden | 7,000 | 415 | 26.30 | 0.833 | 7.57 | 4.48M |
| Garden | 30,000 | 3,013 | 27.32 | 0.865 | 9.88 | 5.84M |
| Kitchen | 7,000 | 389 | 28.86 | 0.902 | 2.89 | 1.63M |
| Kitchen | 30,000 | 2,020 | 31.16 | 0.926 | 3.17 | 1.79M |
<!-- /published -->

Only Phase was run for this report. GPU, input resolution, optimization budget, memory accounting
and evaluation protocols can differ across sources. The published values provide context
without implying a controlled speedup or quality ranking. [Source data](benchmarks/results/references.json)

## How it works

1. **Structure from motion** – SIFT feature extraction and descriptor matching on the GPU,
   geometric verification and loop detection (VLAD) on the CPU, rotation averaging, then global
   positioning and bundle adjustment solved on the GPU. The result contains camera poses,
   intrinsics, colored sparse points and their observations.
2. **Dense points** – Depth Anything 3 Small (ONNX Runtime) predicts a depth map per view; each map
   is fitted to the SfM points the view observes, and only points that neighbouring views agree on
   are kept.
3. **Gaussian splatting** – a Vulkan trainer (projection, tile binning, radix sort, compositing,
   backward pass, Adam, densification) that starts from the SfM points plus the dense points.

The libraries share cached images and in-memory results. The CLI can also exchange a standard
sparse reconstruction and PLY files with other tools.

## Requirements

| | |
|---|---|
| Windows | Windows 10/11 x64, Visual Studio 2022 (MSVC), a GPU driver with Vulkan 1.3 |
| Linux | x86_64, GCC 11 or later (tested with GCC 11.4 and 13.4 on Ubuntu 22.04 and GCC 13.3 on Ubuntu 24.04), Ninja, Python 3, a GPU driver with Vulkan 1.3 and the Vulkan loader (`libvulkan.so.1`) |
| macOS | **macOS 15.5 or later on Apple silicon** (Vulkan runs on Metal through MoltenVK, fetched by the build; no Vulkan SDK needed) |
| GPU | Vulkan 1.3 with compute subgroup size control that allows **32-wide subgroups** (current NVIDIA, AMD, Intel and Apple GPUs) |
| Build tools | CMake 3.30 or later, Git; the FFmpeg build fetches its own tools (MSYS2 on Windows, GNU make on macOS and Linux, NASM on Linux) |
| Model export | [uv](https://docs.astral.sh/uv/) (Python 3.12); not needed where a [model package](#depth-model) is published |

On Linux the build, the CPU tests and the depth step are tested. The Vulkan steps (`sfm`, `train` and
`run`) have not been run on a Linux GPU yet. Depth inference uses the CPU there.

## Build

```
cmake -S . -B build -G "Visual Studio 17 2022"     # or: -G "Ninja Multi-Config"
cmake --build build --config Release
```

Linux needs the Ninja generator, and a newer CMake than Ubuntu 22.04 and 24.04 package (3.30 or
later, from [cmake.org](https://cmake.org/download/)):

```
sudo apt install build-essential git ninja-build python3 libvulkan1
cmake -S . -B build -G "Ninja Multi-Config"
cmake --build build --config Release
```

`build/Release/` then holds the programs with the third-party libraries they need, and can be moved as
a whole on this machine or to one whose glibc and libstdc++ are at least as new.

The source and build paths must not contain spaces: FFmpeg and GNU make refuse them.

The first configure downloads and builds the pinned third-party libraries into `build/_deps`
(Eigen, oneTBB, glog, glslang, Vulkan headers, VMA, ONNX Runtime, a minimal LGPL FFmpeg, and on
macOS the prebuilt MoltenVK). Programs land in `build/Release/`.

On macOS, `-Dphase_apple_vulkan_driver=kosmickrisp` builds Mesa's KosmicKrisp driver and the Vulkan
loader from source instead of MoltenVK (macOS 26 or later; the first configure also downloads LLVM,
about 1.5 GB). MoltenVK is the default because its compute kernels run faster: on the garden scene
(5,000 iterations, Apple M1 Pro), Gaussian optimization took 120 s on MoltenVK with fast math and
249 s on KosmicKrisp.

## Depth model

The depth step needs Depth Anything 3 Small as ONNX, in `models/depth_anything/` beside the program.
There are two ways to get it.

**Download, for a CMake project that links Phase.** `phase_package_depth_model(my_app)` puts the
model beside `my_app`. It downloads the package of
[this release](https://github.com/chanchoen/phase_reconstruction/releases/tag/models-depth-anything-3-small-v1)
(23 MB) once, when the project is configured, and checks the SHA-256 pinned in
`cmake/external/depth_model.json`. It needs neither Python nor uv.

| Platform | Precision | Package |
|---|---|---|
| Windows, Linux | `int8-weights` | published |
| macOS | `int8-qdq` (for CoreML) | published |

For a build without network access, pass `-DPHASE_DEPTH_MODEL_DIR=<folder>` with a folder that holds
`manifest.json` and `depth_anything_3_small.onnx`.

**Export, for the CLI of this repository or your own package.**

```
uv run python scripts/package_depth_model.py            # -> build/Release/models/depth_anything/
```

It downloads the DA3-SMALL checkpoint (Apache-2.0) from Hugging Face at a pinned revision and the
official model code from GitHub at a pinned commit, exports one ONNX graph with dynamic image size,
quantizes the weights (int8; a CoreML-friendly form on macOS), checks the result against the
PyTorch model and writes a manifest the C++ code verifies. Only DA3-SMALL is used: the larger
Depth Anything 3 checkpoints are licensed CC BY-NC.

Maintainers publish the export of their platform with the `gh` CLI, once on Windows and once on macOS:

```
uv run python scripts/upload_depth_model.py --dry-run   # packages and checks only
uv run python scripts/upload_depth_model.py             # uploads, then pins URL and SHA-256
```

Commit `cmake/external/depth_model.json` afterwards. A published package is never replaced, because
every published source pins its hash; a new model needs a new `tag` in that file.

Without the model, `run` trains from the SfM points alone and says so.

## Use

```
phase_reconstruction run --video capture.mp4 --out work/
```

writes `work/frames/keyframes/`, `work/dataset/` (images, poses and sparse points), `work/dense_points.ply` and
`work/splats.ply` (standard 3DGS PLY, opens in common splat viewers).

The steps one by one:

```
phase_reconstruction extract --video capture.mp4 --out work/frames
phase_reconstruction sfm     --images work/frames/keyframes --out work/dataset
phase_reconstruction depth   --dataset work/dataset --out work/dense_points.ply
phase_reconstruction train   --dataset work/dataset --init work/dense_points.ply --out work/splats.ply
```

### Image size and intermediate data

- Photos and video frames are stored at up to **800 pixels on the long side**. Smaller images
  keep their size. With `--video-max-long-side`, zero and values above 800 now use 800.
  A smaller positive integer lowers the limit. The default sampling rate remains 10 fps.
- `--matcher auto` now uses sequential matching at every image count. Select
  `--matcher exhaustive` explicitly for all pairs.
- Training runs `--iterations-per-image` times the number of training images (10 by default)
  and never less than 3,000 (`draft`), 5,000 (`standard`) or 10,000 (`high`) iterations: 185
  images train for 5,000 iterations at `standard`, 1,000 images for 10,000. Training ends early
  only when it is stopped or runs out of memory; no quality target ends it.
- `run` shares one image cache across the stages. The cache can spill to temporary storage
  (on Linux, set `TMPDIR` to a folder on disk where `/tmp` is kept in memory).
  Frame selection preserves the original video indices and timestamps. `extract` writes JPEG
  frames to `keyframes/` or, with `--all-frames`, `decoded/`. Use a fresh output directory
  for each capture. Existing directories are preserved.
- `sfm` and `run` export upright PNG copies of the stored images to `images/` and a binary
  sparse model to `sfm/sparse/`. Each image name gains a `.png` suffix to avoid collisions.
  The relative path in `image_root.txt` makes the dataset relocatable. Legacy absolute paths
  are still accepted. A separate `extract` step adds a JPEG encode/decode cycle.
- `--dataset` also accepts `images/` with a pose model in `sparse/0/` or `sparse/`: the files
  `cameras`, `images` and `points3D`, all `.bin` or all `.txt`. Imported camera intrinsics are
  scaled before undistortion. Training aligns the world up direction. `depth` writes points in
  the input dataset coordinates and `train --init` applies the same alignment as for the
  cameras. PLY stores XYZ, RGB and spacing. The in-memory path also retains point observations,
  cameras and view names.

`phase_reconstruction help` lists every option (frame rate, matcher, camera model, point spacing,
quality preset, holdout views for PSNR/SSIM).

## Use as a library

Another CMake project can fetch this repository and link the module libraries
(`phase::base`, `phase::vulkan`, `phase::sfm`, `phase::depth`, `phase::splat`, `phase::video`);
the include directories (`src/`) and the third-party headers come with them. The example below
turns a folder of photos into camera poses and a splat PLY.

`CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.30)
project(photos_to_splats LANGUAGES C CXX)

include(FetchContent)
FetchContent_Declare(phase_reconstruction
	GIT_REPOSITORY https://github.com/chanchoen/phase_reconstruction.git
	GIT_TAG        main)
FetchContent_MakeAvailable(phase_reconstruction)

add_executable(photos_to_splats main.cc)
target_link_libraries(photos_to_splats PRIVATE phase::sfm phase::splat phase::video)
phase_copy_runtime_files(photos_to_splats)
```

`main.cc`:

```cpp
// Photos -> camera poses (structure from motion) -> 3D Gaussian splats, through the libraries.
//   photos_to_splats <image folder> <work folder>
#include <filesystem>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/geometry/optimization/optimization_quality_settings_calculator.h"
#include "core/geometry/splatting/gaussian_set_initializer_with_sfm_points.h"
#include "core/io/image/image_file_lister.h"
#include "core/io/path/relative_path_calculator.h"
#include "core/io/ply/splat_ply_writer.h"
#include "core/module/input/stored_image_folder_reader.h"
#include "core/module/reconstruction/pose_solve/pose_solve_with_sfm.h"
#include "core/module/reconstruction/training/gaussian_scene_optimizer.h"
#include "infrastructure/progress/progress_reporter_with_stream.h"
#include "infrastructure/sfm/sparse_mapper_with_global_positioning.h"
#include "infrastructure/sfm/vulkan/bundle_adjustment_solver_with_vulkan.h"
#include "infrastructure/sfm/vulkan/global_positioning_solver_with_vulkan.h"
#include "infrastructure/sfm/vulkan/image_feature_extractor_with_vulkan.h"
#include "infrastructure/sfm/vulkan/image_feature_matcher_with_vulkan.h"
#include "infrastructure/sfm/vulkan/structure_from_motion_device.h"
#include "infrastructure/splat/training/splat_rasterizer_factory_with_vulkan.h"

namespace fs = std::filesystem;
using namespace phase;

int main(int argc, char** argv) {
  if (argc != 3) {
    std::cerr << "usage: photos_to_splats <image folder> <work folder>\n";
    return 2;
  }
  const fs::path images = argv[1];
  const fs::path work = argv[2];
  fs::create_directories(work);
  auto cache = std::make_shared<core::cache::ViewImageCache>();

  // 1. Structure from motion on the GPU: SIFT, matching, global positioning, bundle adjustment.
  auto device = std::make_shared<infrastructure::sfm::StructureFromMotionDevice>();
  core::module::PoseSolveWithSfmOptions sfm_options;
  auto paths = core::io::ImageFileLister::Run(images);
  auto progress = std::make_shared<infrastructure::progress::ProgressReporterWithStream>(
      &std::cout, "images");
  auto folder = core::module::StoredImageFolderReader::Run(paths, *cache, progress, {});
  if (folder.is_stopped() || !folder.failure_path().empty()) return 1;
  std::vector<std::string> names;
  std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>> sources;
  for (std::size_t i = 0; i < paths.size(); ++i) {
    auto name = core::io::RelativePathCalculator::Run(paths[i], images);
    if (!name) return 1;
    names.push_back(*name);
    sources.emplace(*name, folder.sources()[i]);
  }
  sfm_options.set_stored_images(sources);
  sfm_options.set_view_image_cache(cache);
  core::module::PoseSolveWithSfmResult solved = core::module::PoseSolveWithSfm::Run(
      names, sfm_options,
      std::make_shared<infrastructure::sfm::ImageFeatureExtractorWithVulkan>(device),
      std::make_shared<infrastructure::sfm::ImageFeatureMatcherWithVulkan>(device),
      std::make_shared<infrastructure::sfm::SparseMapperWithGlobalPositioning>(
          std::make_shared<infrastructure::sfm::GlobalPositioningSolverWithVulkan>(device),
          std::make_shared<infrastructure::sfm::BundleAdjustmentSolverWithVulkan>(device)),
      std::make_shared<infrastructure::progress::ProgressReporterWithStream>(&std::cout, "sfm"));
  if (solved.is_stopped() || solved.failure() != core::module::PoseSolveWithSfmFailure::kNone) {
    std::cerr << "structure from motion failed (code " << static_cast<int>(solved.failure())
              << ")\n";
    return 1;
  }
  const domain::frame::SparseModel& model = *solved.model();
  std::cout << "registered " << solved.registration().registered_count() << " images, "
            << model.point_positions().rows() << " points\n";

  // 2. Start Gaussians from the sparse points.
  const core::geometry::SfmPointInitialization start =
      core::geometry::GaussianSetInitializerWithSfmPoints::Run(
          model.point_positions(), model.point_colors(), model.point_errors(),
          core::geometry::SfmPointInitializationOptions());
  if (start.gaussians() == nullptr) {
    std::cerr << "no start Gaussians\n";
    return 1;
  }

  // 3. Train on Vulkan compute at the Standard quality preset.
  infrastructure::splat::SplatRasterizerFactoryWithVulkan rasterizers;
  const auto rasterizer = rasterizers.Create();
  if (rasterizer == nullptr) {
    std::cerr << "no Vulkan 1.3 device with 32-wide compute subgroups\n";
    return 1;
  }
  const domain::splat::OptimizationSettings settings =
      core::geometry::OptimizationQualitySettingsCalculator::Run(
          domain::splat::OptimizationQuality::kStandard, solved.loaded().views().size(),
          core::geometry::OptimizationQualitySettingsCalculator::kDefaultIterationsPerView_,
          domain::splat::OptimizationSettings());
  const auto trained = core::module::GaussianSceneOptimizer::Run(
      *start.gaussians(), solved.loaded().views(), settings, rasterizer, cache, {},
      std::make_shared<infrastructure::progress::ProgressReporterWithStream>(&std::cout, "train"));
  if (trained == nullptr || trained->stop() != core::module::SceneOptimizationStop::kCompleted) {
    std::cerr << "training stopped\n";
    return 1;
  }

  // 4. A standard 3DGS PLY.
  core::io::SplatPlyWriter::Run(trained->gaussians(), work / "splats.ply");
  std::cout << trained->gaussians().size() << " Gaussians -> " << (work / "splats.ply").string()
            << "\n";
  return 0;
}
```

```
cmake -S . -B build -G "Visual Studio 17 2022"     # or: -G "Ninja Multi-Config"
cmake --build build --config Release --target photos_to_splats
build/Release/photos_to_splats photos/ work/        # writes work/splats.ply
```

- Use a multi-config generator and the Release configuration: the third-party libraries are
  built for Release only (`phase_external_build_configs`).
- Call `phase_copy_runtime_files` in the directory that defines the final executable or shared
  library. It copies Phase's own runtime files beside that target after linking. The parent
  deploys libraries it provides, including any execution provider DLLs.
- The CLI and unit tests default to ON for standalone builds and OFF when embedded
  (`PHASE_BUILD_CLI` and `PHASE_BUILD_TESTS`).
- `ImageFileLister` lives in `phase::video`; the depth step is `phase::depth`
  (`DepthEstimatorFactoryWithDepthAnything` takes the model folder, which
  `phase_package_depth_model` fills: see [Depth model](#depth-model)). `apps/cli/reconstruction_steps.cc`
  shows every step, depth and the held-out check included.

### Sharing dependencies with the parent project

Define the following targets before adding Phase with `FetchContent_MakeAvailable` or
`add_subdirectory`. Phase skips each matching download and build. Missing dependencies use
the same pinned versions as the standalone build, under Phase's own binary directory.
Use aliases for existing targets with other names. A separate CMake configure process cannot
see the parent targets.

| Key | Parent target | What to provide |
|---|---|---|
| `eigen` | `Eigen3::Eigen` | Eigen headers for Phase and Spatial-Hash |
| `json` | `nlohmann_json::nlohmann_json` | nlohmann/json headers |
| `nanoflann` | `nanoflann::nanoflann` | nanoflann headers |
| `tiny_ply` | `tinyply::tinyply` | Headers and exactly one compiled tinyply implementation |
| `zlib` | `ZLIB::ZLIB` | zlib headers and library |
| `tbb` | `TBB::tbb` | oneTBB headers and library |
| `onnxruntime` | `onnxruntime::onnxruntime` | ONNX Runtime headers and library with DirectML on Windows or CoreML on macOS |
| `ffmpeg` | `FFmpeg::FFmpeg` | FFmpeg 8.1 headers and the shared libraries avformat, avcodec, swscale and avutil, built with at least the `file` protocol and the demuxers, decoders and parsers of [Phase's own build](cmake/external/fetch_content/ffmpeg.cmake) |

With `ffmpeg` from the parent, the parent also ships the FFmpeg runtime files and license
(LGPL, see `NOTICE`). A decoder missing from its build shows only when a video is opened.

List the dependencies that **must** come from the parent in `PHASE_REQUIRED_PARENT_DEPS`.
Configuration stops before downloading dependencies if a required target is missing or a key
is unknown. Other matching targets are still reused.

```cmake
find_package(Eigen3 CONFIG REQUIRED)
find_package(TBB CONFIG REQUIRED COMPONENTS tbb)
set(PHASE_REQUIRED_PARENT_DEPS eigen tbb)
add_subdirectory(third_party/phase_reconstruction)
target_link_libraries(my_app PRIVATE phase::sfm phase::splat phase::video)
phase_copy_runtime_files(my_app)
```

Use compatible headers, binaries and runtime files for the selected platform and configuration.
Phase checks imported TBB and ONNX Runtime binaries by compiling and linking a small program
for the first configuration in `phase_external_build_configs`. Targets built by the parent and
interface wrappers are checked when the consumer builds. Verify model inference on the chosen
runtime. When enabling Phase's tests with a parent ONNX Runtime, set
`PHASE_PARENT_ONNXRUNTIME_VERSION` to its reported version. Tests reuse `GTest::gtest_main`
when available.

The [consumer test](tests/cmake/parent/CMakeLists.txt) (Windows and Linux) illustrates all eight dependencies.
After the standalone Release build in `build/`, run it from the repository root with

```
cmake -S tests/cmake/parent -B build/host -G "Visual Studio 17 2022"     # or: -G "Ninja Multi-Config"
cmake --build build/host --config Release --target phase_consumer
ctest --test-dir build/host -C Release --output-on-failure
```

### Decoded images to a point cloud or to Gaussian splats

`phase::point_cloud` runs every step behind the headers of `include/phase/`, one class per header.
They need the standard library only and `src/` is not passed on, so they fit a project whose own
headers share paths with `src/`.

```cmake
target_link_libraries(my_app PRIVATE phase::point_cloud)
phase_copy_runtime_files(my_app)
phase_package_depth_model(my_app)      # models/depth_anything/ beside my_app
```

```cpp
#include "phase/point_cloud_reconstructor.h"

const phase::PointCloudReconstructor reconstructor(program_directory / "models");
const auto cloud =
    reconstructor.Run(images, phase::ImageOrder::kInSequence, observer, stop_token);
```

The library takes decoded images only. Reading photo files and videos is the caller's part: the
CLI does it in `apps/cli`, and `phase::video` decodes videos and selects keyframes. `images` is the
caller's `phase::ImageSequence`:

| Member | Contract |
|---|---|
| `size()` | The number of images. The sequence outlives the call. |
| `Name(index)` | The file name in UTF-8, without its folder. It appears in messages, and two images can share it. |
| `Decode(index)` | A `phase::DecodedImage`: 8-bit RGB at full size, row by row from the top, upright (EXIF orientation applied); `width * height * 3` values moved in through `pixels()`. `std::nullopt` when the image cannot be decoded: it is left out and counted. Called from several threads at once. |

The library does not sort the images, and they must come from one camera with fixed settings.
`phase::ImageOrder` says what the order of the sequence means:

| `ImageOrder` | The sequence | Matching |
|---|---|---|
| `kInSequence` | In the order the images were taken in, as the frames of a video are | Each image with the images near it in the sequence, as `--matcher sequential` does |
| `kAnyOrder` | In an order that says nothing, such as photos of several people or file names that do not follow the shooting | Every pair of up to 200 images; above that, each image with the 100 images most similar to it |

`kAnyOrder` matches more pairs, so the pose step takes longer. Progress goes on and a stop request is
answered while the pairs are matched and verified.

For a video, decode its frames at `phase::VideoKeyframeSelector::kFramesPerSecond_` (10 per
second) and let the selector choose the frames to reconstruct from, by the rule the CLI uses
(sharp frames that differ enough from the last chosen one):

```cpp
#include "phase/video_keyframe_selector.h"

const auto keyframes = phase::VideoKeyframeSelector::Run(frames, stop_token);   // frame indices
```

`frames` is an `ImageSequence` again. `Decode` is called once per frame, in order and from the
calling thread, so a decoder that only reads forward can serve it; a frame it cannot decode is
skipped. The result holds the indices of the chosen frames in order, and is `std::nullopt` when
stopped.

Progress and the counts of undecodable and registered images arrive at a
`phase::ReconstructionObserver`, possibly from a worker thread. `Run` returns `nullptr` when
stopped and throws `std::runtime_error` with a message for the user when no result can be made.
A `phase::ReconstructedPointCloud` holds x, y, z and r, g, b of each point; Z is up, and the
scale is arbitrary.

`phase::GaussianSplatReconstructor` goes on to train Gaussian splats, as the CLI's `run` does,
and returns them in memory instead of writing a PLY file:

```cpp
#include "phase/gaussian_splat_reconstructor.h"

const phase::GaussianSplatReconstructor reconstructor(program_directory / "models");
const auto splats =
    reconstructor.Run(images, phase::ImageOrder::kInSequence,
                      phase::GaussianSplatQuality::kStandard,
                      phase::GaussianSplatReconstructor::kDefaultIterationsPerImage_, observer,
                      stop_token);
```

It trains on every image; the qualities are those of `--quality`. A
`phase::ReconstructedGaussianSplats` holds the values a splat PLY file stores, each as one array
with the values of a Gaussian together:

| Member | Values per Gaussian |
|---|---|
| `positions()` | 3: x, y, z |
| `log_scales()` | 3: the natural logarithm of the scale along each axis |
| `rotations()` | 4: the quaternion w, x, y, z |
| `logit_opacities()` | 1: the opacity before the sigmoid |
| `sh_coefficients()` | 3 × (`sh_degree()` + 1)²: r, g, b of each spherical harmonic, the constant term first |

## Libraries

| Library | Contents |
|---|---|
| `phase_base` | data types (cameras, views, sparse model, point cloud), geometry, pose model and PLY files, platform code |
| `phase_vulkan` | Vulkan device, memory (VMA), pipelines, render graph, compute recording |
| `phase_sfm` | SIFT, matching, two-view geometry, view graph, rotation averaging, global positioning, bundle adjustment |
| `phase_depth` | ONNX Runtime inference of Depth Anything 3, depth fitting to SfM points, multi-view agreement |
| `phase_splat` | Gaussian splatting training on Vulkan |
| `phase_video` | FFmpeg decoding and keyframe selection |
| `phase_point_cloud` | decoded images to a point cloud or to Gaussian splats, and video keyframes, behind `include/phase/` |

Source layout (`src/`): `domain/` holds data and its invariants, `core/` the algorithms and the
interfaces (`core/ports/`) that `infrastructure/` implements with Vulkan, ONNX Runtime, FFmpeg and
the operating system. Includes only point inward (domain ← core ← infrastructure);
`tests/check_layers.py` checks it. The C++ namespace is `phase::`.

## Tests

```
cmake --build build --config Release --target phase_unit_test
ctest --test-dir build -C Release
```

GPU tests skip themselves when no Vulkan device meets the baseline. CPU Vulkan drivers such as
Mesa's lavapipe offer at most 16-wide subgroups, so on GPU-less CI machines only the CPU tests run.

## License

Apache License 2.0 (`LICENSE`). Third-party code, derived work and the Depth Anything 3 model are
listed in `NOTICE`; the model license is in `licenses/models/`. FFmpeg is built as LGPL-2.1 shared
libraries; whoever distributes binaries must follow the terms in `NOTICE`.
