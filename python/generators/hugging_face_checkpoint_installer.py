"""A pinned Hugging Face checkpoint as files of the build: linked (copied when a link cannot be
made) from the Hugging Face cache at the pinned revision, which `hf download` fills with the
user's own login. Standard library only; the download runs in the `export` uv dependency group."""

import hashlib
import os
import pathlib
import shutil
import subprocess

from python.common.repository import Repository


class HuggingFaceCheckpointInstaller:
    kHashBlockBytes = 1 << 24

    @staticmethod
    def Run(pin: dict, destinations: list, tag: str):
        """The first of `destinations` once each holds the pinned file (`pin`: hf_repo,
        hf_revision, file, size and, when given, sha256), else None. `tag` names the caller in
        the log."""
        missing = [destination for destination in destinations
                   if not (destination.is_file() and destination.stat().st_size == pin["size"])]
        if not missing:
            print(f"[{tag}] Checkpoint already exists: {destinations[0]}")
            return destinations[0]

        cached = HuggingFaceCheckpointInstaller._EnsureCached(pin, tag)
        if cached is None:
            return None
        for destination in missing:
            destination.parent.mkdir(parents=True, exist_ok=True)
            destination.unlink(missing_ok=True)
            try:
                os.link(cached.resolve(), destination)
            except OSError:
                shutil.copy2(cached, destination)
            print(f"[{tag}] installation done : {destination}", flush=True)
        return destinations[0]

    @staticmethod
    def _EnsureCached(pin: dict, tag: str):
        """The pinned file in the Hugging Face cache, downloaded when absent and checked against the
        pinned size (and SHA-256, when pinned), or None."""
        cached = HuggingFaceCheckpointInstaller._CachePath(pin)
        if not cached.is_file():
            print(f"[{tag}] downloading : {pin['hf_repo']}/{pin['file']} "
                  f"@ {pin['hf_revision'][:12]} ({pin['size'] / 1e9:.2f} GB)", flush=True)
            code = subprocess.call(["uv", "run", "--group", "export", "hf", "download",
                                    pin["hf_repo"], pin["file"], "--revision", pin["hf_revision"]],
                                   cwd=Repository.kRoot)
            if code != 0 or not cached.is_file():
                return None
        if cached.stat().st_size != pin["size"]:
            print(f"[{tag}] {cached} is {cached.stat().st_size} bytes; the pin is {pin['size']}.")
            return None
        if "sha256" in pin and HuggingFaceCheckpointInstaller._Sha256(cached) != pin["sha256"]:
            print(f"[{tag}] {cached} does not match the pinned SHA-256.")
            return None
        return cached

    @staticmethod
    def _Sha256(path: pathlib.Path) -> str:
        digest = hashlib.sha256()
        with open(path, "rb") as stream:
            for block in iter(lambda: stream.read(HuggingFaceCheckpointInstaller.kHashBlockBytes), b""):
                digest.update(block)
        return digest.hexdigest()

    @staticmethod
    def _CachePath(pin: dict) -> pathlib.Path:
        """Where huggingface_hub keeps the pinned file: $HF_HUB_CACHE, else $HF_HOME/hub, else
        huggingface/hub in $XDG_CACHE_HOME or ~/.cache."""
        if os.environ.get("HF_HUB_CACHE"):
            cache = pathlib.Path(os.environ["HF_HUB_CACHE"])
        elif os.environ.get("HF_HOME"):
            cache = pathlib.Path(os.environ["HF_HOME"]) / "hub"
        else:
            user_cache = os.environ.get("XDG_CACHE_HOME") or pathlib.Path.home() / ".cache"
            cache = pathlib.Path(user_cache) / "huggingface" / "hub"
        folder = "models--" + pin["hf_repo"].replace("/", "--")
        return cache.expanduser() / folder / "snapshots" / pin["hf_revision"] / pin["file"]
