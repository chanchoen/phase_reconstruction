"""The Depth Anything 3 Small model of the build: build/<Config>/models/depth_anything/, next
to the engine library, where the engine looks for it.

    1. Up to date: every target folder has a manifest of this contract whose file is there.
    2. Checkpoint: build/models/depth_anything_3_small.safetensors, linked from the Hugging
       Face cache at the pinned revision (kPin; the repository is public).
    3. Source: build/models/depth_anything_3_source, the official code at kSourceCommit. The
       export reads the model code from it; it is not installed as a package.
    4. Export: python/tools/export_depth_anything_onnx.py in the `export` uv dependency group, into
       the first target, in this platform's precision (kPrecision: int8-qdq on macOS for CoreML,
       int8-weights elsewhere), given the model id, contract, export revision and source commit
       this class owns; the other configurations get a copy.

Standard library only: it runs in the build's environment, and the export runs in its own uv
process. Code and checkpoint are Apache-2.0. Only DA3-SMALL is used: the larger
checkpoints of the same code are CC BY-NC.
"""

import json
import pathlib
import shutil
import subprocess
import sys

from python.common.repository import Repository
from python.generators.hugging_face_checkpoint_installer import HuggingFaceCheckpointInstaller


class DepthAnythingGenerator:
    kModelsDir = Repository.kBuildDir / "models"
    kExportScript = Repository.kRoot / "python" / "tools" / "export_depth_anything_onnx.py"

    kFolder = "depth_anything"
    kModelId = "depth_anything_3_small"
    kContract = "depth_anything_v1"
    kPrecision = "int8-qdq" if sys.platform == "darwin" else "int8-weights"
    kPin = {
        "hf_repo": "depth-anything/DA3-SMALL",
        "hf_revision": "e08cab65ca0ec38e7826075418411ab90cab4da3",
        "file": "model.safetensors",
        "size": 137248940,
    }
    kCheckpointName = "depth_anything_3_small.safetensors"
    kSourceRepository = "https://github.com/ByteDance-Seed/Depth-Anything-3.git"
    kSourceCommit = "3d835ec1a5802d64a8b8b15f817a1ab54809bfe4"
    kSourceName = "depth_anything_3_source"
    kManifestName = "manifest.json"
    kManifestSchema = "phasetransition.model_export_manifest/1"
    kExportRevision = 3
    kOnnxFile = f"{kModelId}.onnx"

    @staticmethod
    def Run(configs) -> tuple:
        """(exported, detail): exported False means the model was skipped (never a build
        failure)."""
        targets = [Repository.kBuildDir / config / "models"
                   / DepthAnythingGenerator.kFolder for config in configs]
        if not targets:
            return False, "no configuration to build"
        missing = [target for target in targets if not DepthAnythingGenerator._IsCurrent(target)]
        if not missing:
            return True, "up to date"

        source = next((target for target in targets if target not in missing), None)
        if source is None:
            if shutil.which("uv") is None:
                return False, "the export needs uv (https://docs.astral.sh/uv/)"
            checkpoint = HuggingFaceCheckpointInstaller.Run(
                DepthAnythingGenerator.kPin,
                [DepthAnythingGenerator.kModelsDir / DepthAnythingGenerator.kCheckpointName],
                "DepthAnythingGenerator")
            if checkpoint is None:
                return False, "the DA3-SMALL checkpoint could not be downloaded"
            code = DepthAnythingGenerator._EnsureSource()
            if code is None:
                return False, "the Depth Anything 3 source could not be fetched"
            source = missing.pop(0)
            if not DepthAnythingGenerator._Export(code, checkpoint, source):
                return False, "export failed (see the log above)"
        for target in missing:
            print(f"[DepthAnythingGenerator] copying {source} -> {target}", flush=True)
            shutil.copytree(source, target, dirs_exist_ok=True)
        folders = ", ".join(target.relative_to(Repository.kRoot).as_posix()
                            for target in targets)
        return True, f"exported to {folders}"

    @staticmethod
    def _IsCurrent(directory: pathlib.Path) -> bool:
        try:
            manifest = json.loads((directory / DepthAnythingGenerator.kManifestName).read_text(
                encoding="utf-8"))
        except (OSError, json.JSONDecodeError):
            return False
        if (manifest.get("schema") != DepthAnythingGenerator.kManifestSchema
                or manifest.get("model_id") != DepthAnythingGenerator.kModelId
                or manifest.get("contract") != DepthAnythingGenerator.kContract
                or manifest.get("precision") != DepthAnythingGenerator.kPrecision
                or manifest.get("export_revision") != DepthAnythingGenerator.kExportRevision):
            return False
        files = {entry.get("file"): entry.get("size") for entry in manifest.get("files", [])}
        path = directory / DepthAnythingGenerator.kOnnxFile
        return (DepthAnythingGenerator.kOnnxFile in files and path.is_file()
                and path.stat().st_size == files[DepthAnythingGenerator.kOnnxFile])

    @staticmethod
    def _EnsureSource():
        """The checkout at kSourceCommit, or None. One shallow fetch of that commit."""
        directory = DepthAnythingGenerator.kModelsDir / DepthAnythingGenerator.kSourceName
        if DepthAnythingGenerator._Head(directory) == DepthAnythingGenerator.kSourceCommit:
            return directory
        print(f"[DepthAnythingGenerator] fetching {DepthAnythingGenerator.kSourceRepository} "
              f"@ {DepthAnythingGenerator.kSourceCommit[:8]}", flush=True)
        shutil.rmtree(directory, ignore_errors=True)
        directory.mkdir(parents=True, exist_ok=True)
        steps = (["git", "init", "--quiet"],
                 ["git", "fetch", "--quiet", "--depth", "1",
                  DepthAnythingGenerator.kSourceRepository, DepthAnythingGenerator.kSourceCommit],
                 ["git", "checkout", "--quiet", "FETCH_HEAD"])
        for step in steps:
            if subprocess.call(step, cwd=directory) != 0:
                return None
        if DepthAnythingGenerator._Head(directory) != DepthAnythingGenerator.kSourceCommit:
            return None
        return directory

    @staticmethod
    def _Head(directory: pathlib.Path) -> str:
        if not (directory / ".git").is_dir():
            return ""
        done = subprocess.run(["git", "rev-parse", "HEAD"], cwd=directory, capture_output=True,
                              text=True)
        return done.stdout.strip() if done.returncode == 0 else ""

    @staticmethod
    def _Export(source: pathlib.Path, checkpoint: pathlib.Path,
                output_dir: pathlib.Path) -> bool:
        print(f"[DepthAnythingGenerator] exporting the ONNX model to {output_dir} ...", flush=True)
        code = subprocess.call(["uv", "run", "--group", "export", "python",
                                str(DepthAnythingGenerator.kExportScript),
                                "--source", str(source), "--checkpoint", str(checkpoint),
                                "--output_dir", str(output_dir),
                                "--precision", DepthAnythingGenerator.kPrecision,
                                "--model_id", DepthAnythingGenerator.kModelId,
                                "--contract", DepthAnythingGenerator.kContract,
                                "--export_revision", str(DepthAnythingGenerator.kExportRevision),
                                "--source_commit", DepthAnythingGenerator.kSourceCommit],
                               cwd=Repository.kRoot)
        if code != 0:
            print(f"[DepthAnythingGenerator] export failed with exit code {code}")
            return False
        print("[DepthAnythingGenerator] ONNX export complete.")
        return True
