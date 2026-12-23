"""Uploads this platform's depth model package to the GitHub release the CMake function
phase_package_depth_model downloads it from, and pins it in cmake/external/depth_model.json.

    uv run python scripts/upload_depth_model.py --dry-run    # packages and checks only
    uv run python scripts/upload_depth_model.py [--yes]

Needs the gh CLI, logged in with write access to the repository. Run it once on Windows
(int8-weights, also for Linux) and once on macOS (int8-qdq): the first run creates the release, the
other adds its package. Then commit depth_model.json.

A published package is never replaced, because every published source pins its hash. A new model
needs a new "tag" in depth_model.json.
"""

import argparse
import pathlib
import shutil
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))

from python.common.repository import Repository  # noqa: E402
from python.generators.depth_anything_generator import DepthAnythingGenerator  # noqa: E402
from python.release.depth_model_packager import DepthModelPackager  # noqa: E402
from python.release.depth_model_release import DepthModelRelease  # noqa: E402


def Main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--dry-run", action="store_true", help="package and check, upload nothing")
    parser.add_argument("--yes", action="store_true", help="do not ask before the upload")
    options = parser.parse_args()
    if shutil.which("gh") is None:
        sys.exit("[FAIL] gh CLI not found; install it from https://cli.github.com and run "
                 "`gh auth login`")

    exported, detail = DepthAnythingGenerator.Run(["Release"])
    if not exported:
        sys.exit(f"[FAIL] {detail}")
    package = DepthModelPackager.Run(
        Repository.kBuildDir / "Release" / "models" / DepthAnythingGenerator.kFolder)
    sha256 = DepthModelRelease.Sha256(package.read_bytes())
    print(f"[OK] {package} ({package.stat().st_size} bytes, SHA-256 {sha256})")

    release = DepthModelRelease()
    assets = release.ReadAssets()
    uploaded = assets is not None and package.name in assets
    if uploaded and assets[package.name] != f"sha256:{sha256}":
        sys.exit(f"[FAIL] release {release.tag} already holds another {package.name}; a new model "
                 f"needs a new tag in {release.kPinFile.name}")
    state = ("holds this package" if uploaded else "will be created" if assets is None
             else "exists, the package will be added")
    print(f"[OK] release {release.tag} in {release.repository} {state}")
    if options.dry_run:
        print("Dry run: nothing was uploaded or pinned.")
        return 0

    if not uploaded:
        if not options.yes and input(f"Publish {package.name} to {release.repository}? [y/N] "
                                     ).strip().lower() not in ("y", "yes"):
            sys.exit("Cancelled.")
        release.Upload(package, exists=assets is not None)
    release.Pin(DepthAnythingGenerator.kPrecision, package)
    print(f"[OK] pinned {release.Url(package)}; commit {release.kPinFile.name}")
    return 0


if __name__ == "__main__":
    sys.exit(Main())
