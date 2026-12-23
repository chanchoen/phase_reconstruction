# Contributing

## Where the code comes from

`src/`, `tests/unit/`, `python/` and the generated files under `cmake/generated/` are exported
from the maintainer's main code base, where the same code runs inside a larger application.
`export_manifest.json` lists every exported file. A change to those files is applied there
first and arrives here with the next export, so pull requests that touch them are ported by
hand and may come back in a slightly different form.

Files this repository owns directly: `CMakeLists.txt`, `src/libraries.cmake`,
`tests/CMakeLists.txt`, `cmake/` (except `cmake/generated/`), `apps/`, `include/`,
`scripts/`, `tests/apps/`, the documents and the license files.

## Code rules (short form)

- C++20, `phase::` namespace; a file pair (`name.h` / `name.cc`) is named in snake_case after
  the main class it holds (its options and result classes sit beside it).
- Layers: `domain` (data and invariants) ← `core` (algorithms and `core/ports` interfaces) ←
  `infrastructure` (Vulkan, ONNX Runtime, FFmpeg, the operating system). A layer never includes
  an outer one; `python tests/check_layers.py` checks the include directions.
- Third-party headers are included only through `src/wrapped_external/*_include.h`.
- Operating-system branches live only in `src/infrastructure/platform/{posix,windows}/`.
- No diagnostic switches or alternative code paths behind flags: one path per behaviour.
- Every behaviour change comes with a unit test in `tests/unit/` (same relative path as the
  source). GPU tests skip themselves when no suitable Vulkan device is present.
