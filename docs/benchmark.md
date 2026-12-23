# Benchmark guide

[Back to the results](../README.md#performance) · [Garden trials](../benchmarks/results/garden.json) · [Kitchen trials](../benchmarks/results/kitchen.json)

## What was measured

The measured core is from revision `005311be939b66da743c36ed8542cd7b77937b51`.
The optional [measurement executable](../benchmarks/measure.cc) calls the CLI adapters,
Vulkan optimizer and render evaluator. Its validation split is applied **before** depth
estimation. The regular CLI retains its original behavior and splits at training time.
Both use all available poses and sparse geometry. This distinction matters when reproducing scores.

- **Inputs** — [Mip-NeRF 360](https://jonbarron.info/mipnerf360/), Barron et al., CVPR 2022.
  Garden has 185 photographs at 5187 × 3361 and Kitchen has 279 at 3115 × 2078.
  Both use the complete image folder. File sizes and CRC32 values for 464 JPEGs and the six
  provided model files were checked against the public `360_v2.zip`. The working copy
  restores 23 damaged Kitchen JPEGs from that archive. No frames were synthesized.
- **Host** — Windows 11 Home, Ryzen 9 7945HX, 32 GB RAM, RTX 4070 Laptop GPU with 8 GB
  dedicated memory, NVIDIA driver 617.71, Visual Studio 2022, CMake 3.30, Release x64.
- **Photo reconstruction** — Phase solves a shared simple-radial camera with sequential matching,
  overlap 10 and an 800 px long-side cap. Depth Anything 3 Small with quantized weights uses
  0.02 spacing in scene units. The default point budget is 200,000 including the retained sparse points. Standard
  runs 5,000 optimizer iterations. The pose timing includes reading photos and writing PNGs
  and a sparse model. The inner SfM timing is reported separately.
- **Validation** — Sort registered image names and reserve indices 0, 8, 16, … . Measure
  PSNR in dB and SSIM on clamped RGB renderings at the prepared view resolution, averaging
  views equally. Pose estimation and sparse reconstruction use observations from test
  photographs. This evaluates novel view synthesis with known test cameras. It does not
  test recovery of entirely unseen camera poses.
- **Aggregation** — Each row represents three fresh processes, one at a time. Per-column
  medians can come from different trials. Disk and shader caches were left in place.
  Small variations in GPU scheduling, laptop power and background load can affect times.
  The raw files record the exact split, counts, timing breakdown and peak memory for each trial.

## Stage times

All times are in seconds. Input covers reading photos, pose estimation and dataset export.
Init includes dense point selection and Gaussian initialization. Train covers the optimizer
call. Wall includes all file writes and process overhead.

<!-- stages -->
| Run | Train / test | Input | Depth | Init | Train | Eval | Wall |
|:---|---:|---:|---:|---:|---:|---:|---:|
| Garden | 161 / 24 | 36.6 | 21.0 | 0.06 | 40.2 | 0.83 | 105.7 |
| Kitchen | 244 / 35 | 47.9 | 30.9 | 0.72 | 36.9 | 1.02 | 119.4 |
<!-- /stages -->

## Depth initialization

<!-- selection -->
| Run | Budget | Sparse | Depth candidates | Added | Initial |
|:---|---:|---:|---:|---:|---:|
| Garden | 200,000 | 52,306 | 1,022,663 | 51,753 | 104,059 |
| Kitchen | 200,000 | 135,574 | 1,995,207 | 64,348 | 199,922 |
<!-- /selection -->

The [point selector](../src/core/geometry/sampling/point_budget_selector_with_voxel_hash.cc)
keeps all sparse points. It adds depth candidates only up to the remaining budget after
voxel filtering. The budget applies to initialization. Optimization can increase the
Gaussian count as training progresses.

## Memory and file size

<!-- memory -->
| Run | Wall range (s) | RAM (GB) | Dedicated GPU (GB) | PLY (MB) |
|:---|---:|---:|---:|---:|
| Garden | 99.4–106.8 | 2.34 | 2.86 | 186.0 |
| Kitchen | 118.4–120.7 | 2.86 | 2.42 | 135.3 |
<!-- /memory -->

RAM is the maximum observed process peak working set. GPU memory is the sampled peak of
the Windows GPU Process Memory dedicated usage counters across adapters for the process.
The runner polls approximately every 200 ms. Short spikes may be missed. Values cover
the entire process, including reconstruction and validation where applicable. GB and MB
are decimal. PLY size counts the exported splats only.

## Reproduce

Start in the repository root. Use the same [build requirements](../README.md#requirements)
and [model packaging steps](../README.md#depth-model) as the CLI. The ONNX model used here
has SHA-256 `c8ebc727827515ae27d511b9c735f2fb137090d40993b7f7e5117273d4d50de5`.
The reporting scripts use Python 3.12. Rendering also requires FFmpeg with libx264
and the Segoe UI and Consolas fonts on Windows, or the DejaVu fonts (`fonts-dejavu-core`) on Linux.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -DPHASE_BUILD_CLI=ON
cmake --build build --config Release --target phase_measure phase_render --parallel 6
python -m pip install psutil requests numpy scipy pillow opencv-python
```

The data root should contain `garden/images`, `garden/sparse/0`, `kitchen/images`
and `kitchen/sparse/0`. The optional verification command reads the public ZIP index,
copies valid files and downloads only ranges needed for missing or damaged entries.
It expects a new output directory and preserves the source files.

```powershell
python benchmarks/verify_data.py PATH_TO_MIPNERF360 build/verified
python benchmarks/run_benchmark.py build/verified
python benchmarks/collect_metrics.py
python benchmarks/generate_charts.py
python benchmarks/render_demo.py build/bench/garden/photos-1
python benchmarks/render_demo.py build/bench/kitchen/photos-1
```

The runner stores the log, image split, PLY and measurements under
`build/bench/<scene>/photos-<repeat>/`. Completed trials with a metrics file are
skipped when resuming. Set `--work` to a fresh directory for a new campaign.
The aggregation script requires three runs per scene and Windows GPU
memory counters. The application itself has no Python dependency.

## How the videos were made

Each video uses the first full photo trial, including its own holdout scores.
The point views project the recovered sparse tracks and depth cloud. A least-squares
intersection of optical axes defines the orbit center. Circular interpolation of capture
distances and elevations produces a 288-frame trajectory. Phase renders it directly from
the final PLY on Vulkan. The last two comparisons use the exact held-out cameras and
undistorted image targets. The 1280 × 720 layout scales the images for presentation.
Video encoding and playback are outside all benchmark timings. The 24 fps playback rate
is fixed during editing.

## External measurements

No external reconstruction or training executable was run. The
[reference data](../benchmarks/results/references.json) records reported conditions and URLs.

- [gsplat evaluation](https://github.com/nerfstudio-project/gsplat/blob/main/docs/source/tests/eval.rst)
  gives individual scene tables for 3DGS on a TITAN RTX and identifies training revision
  `6acdce4`. We used its Garden and Kitchen rows. Its train-memory accounting differs from
  the process peak above. LPIPS is retained in the source data only.
- [3DGS-Pipeline](https://github.com/ShrikanthX/3DGS-Pipeline) reports sparse counts on Garden
  with DISK and LightGlue. Its 40.1 min COLMAP row covers an entire training pipeline.
  A comparable standalone Kitchen pose time was unavailable.
- [visloc-rs](https://github.com/rsasaki0109/visloc-rs) reports 445/454 images registered
  in 200.7 s for the incremental COLMAP 4.2 mapper and 454/454 in 184.4 s for the global
  mapper. These are mapper-only results on 13 ETH3D DSLR training scenes, using shared
  feature matches and four threads. They are excluded from both Mip-NeRF 360 tables.

## Historical benchmark

These measurements were made with [PhaseTransition](https://chanchoen.github.io/PhaseTransition/)
0.2.0 on 185 photos of Mip-NeRF 360 *garden* before the current input and matching policies.

| | Pose Solve | Gaussian Splatting | Photos registered | PSNR | SSIM | Gaussians |
|---|---|---|---|---|---|---|
| Windows | 76.4 s | 55.1 s | 185 / 185 | 27.74 dB | 0.860 | 749,997 |
| macOS | 269.2 s | 134.3 s | 185 / 185 | 27.76 dB | 0.860 | 749,790 |

- Machines: Windows 11 (RTX 4070 Laptop 8 GB, Ryzen 9 7945HX, 32 GB) and macOS 26 (MacBook Pro,
  Apple M1 Pro, 16 GB).
- Pose Solve: SIFT features, matching and the mapper with its bundle adjustment run as Vulkan
  compute, pair verification on the CPU, with the sequential matcher (`--matcher sequential`).
- Gaussian Splatting: depth estimation, initialization, optimization at the Standard preset (5,000
  iterations) and the held-out check, on the photos at a long side of 800 px, without the time to
  load them. Every 8th photo is held out (24 views); PSNR and SSIM are their means.
- Dataset: [Mip-NeRF 360](https://jonbarron.info/mipnerf360/) (Barron et al., CVPR 2022).

