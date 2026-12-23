import hashlib
import json
import pathlib
import subprocess
import urllib.request

from python.common.repository import Repository


class DepthModelRelease:
    """The GitHub release that holds the depth model packages, and cmake/external/depth_model.json,
    which names it and pins the URL and SHA-256 of each published package by precision
    (cmake/util/runtime_files.cmake downloads them)."""

    kPinFile = Repository.kRoot / "cmake" / "external" / "depth_model.json"
    kNotes = ("Depth Anything 3 Small by the Depth Anything 3 Team (ByteDance), converted from the "
              "DA3-SMALL checkpoint to ONNX with int8 weights by scripts/package_depth_model.py. "
              "Apache License 2.0 (LICENSE.txt in each package). The CMake function "
              "phase_package_depth_model downloads these files. int8-weights: Windows and Linux; "
              "int8-qdq: macOS.")

    def __init__(self):
        self.pins = json.loads(self.kPinFile.read_text(encoding="utf-8"))
        self.repository = self.pins["repository"]
        self.tag = self.pins["tag"]

    def Url(self, package: pathlib.Path) -> str:
        return f"https://github.com/{self.repository}/releases/download/{self.tag}/{package.name}"

    def ReadAssets(self):
        """{name: "sha256:<hex>"} of the release, or None when it does not exist."""
        done = subprocess.run(["gh", "api", f"repos/{self.repository}/releases/tags/{self.tag}"],
                              capture_output=True, text=True, encoding="utf-8")
        if done.returncode == 0:
            return {asset["name"]: asset.get("digest")
                    for asset in json.loads(done.stdout)["assets"]}
        if "HTTP 404" in done.stderr:
            return None
        raise RuntimeError(f"the releases of {self.repository} cannot be read: "
                           f"{done.stderr.strip()}")

    def Upload(self, package: pathlib.Path, exists: bool) -> None:
        """Never the latest release and never over an asset: published sources pin its hash."""
        if exists:
            command = ["gh", "release", "upload", self.tag, str(package)]
        else:
            command = ["gh", "release", "create", self.tag, str(package),
                       "--title", self.pins["title"], "--notes", self.kNotes, "--latest=false"]
        subprocess.run([*command, "--repo", self.repository], check=True)

    def Pin(self, precision: str, package: pathlib.Path) -> None:
        """Downloads the package the way a build does and pins it when it is the uploaded one."""
        url, sha256 = self.Url(package), self.Sha256(package.read_bytes())
        with urllib.request.urlopen(url, timeout=120) as response:
            if self.Sha256(response.read()) != sha256:
                raise RuntimeError(f"{url} is not the uploaded package")
        self.pins["packages"][precision] = {"url": url, "sha256": sha256}
        self.kPinFile.write_text(json.dumps(self.pins, indent=2) + "\n", encoding="utf-8",
                                 newline="\n")

    @staticmethod
    def Sha256(data: bytes) -> str:
        return hashlib.sha256(data).hexdigest()
