"""Downloads Depth Anything 3 Small (Apache-2.0) and packages it as the ONNX model
phase_reconstruction runs, into build/<Config>/models/depth_anything/ (next to the programs,
where they look for it).

    uv run python scripts/package_depth_model.py [--configs Release Debug] [--models-dir DIR]

With --models-dir the packaged folder is also copied to DIR/depth_anything/, for a program built
outside this repository.

Steps (python/generators/depth_anything_generator.py): the checkpoint
depth-anything/DA3-SMALL at a pinned revision from Hugging Face, the official code at a pinned
commit from GitHub, then the export (python/tools/export_depth_anything_onnx.py, in the `export`
uv dependency group). Only DA3-SMALL is used: the larger checkpoints are CC BY-NC.
"""

import argparse
import pathlib
import shutil
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))

from python.common.repository import Repository  # noqa: E402
from python.generators.depth_anything_generator import DepthAnythingGenerator  # noqa: E402


def Main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--configs", nargs="+", default=["Release"])
    parser.add_argument("--models-dir", type=pathlib.Path)
    args = parser.parse_args()
    exported, detail = DepthAnythingGenerator.Run(args.configs)
    print(f"[package_depth_model] {detail}")
    if not exported:
        return 1
    if args.models_dir is not None:
        folder = DepthAnythingGenerator.kFolder
        packaged = Repository.kBuildDir / args.configs[0] / "models" / folder
        shutil.copytree(packaged, args.models_dir / folder, dirs_exist_ok=True)
    return 0


if __name__ == "__main__":
    sys.exit(Main())
