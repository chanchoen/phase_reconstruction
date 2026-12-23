"""The folders of this repository. Standard library only."""

import pathlib


class Repository:
    kRoot = pathlib.Path(__file__).resolve().parents[2]
    kBuildDir = kRoot / "build"
