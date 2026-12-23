import pathlib
import zipfile

from python.common.repository import Repository
from python.generators.depth_anything_generator import DepthAnythingGenerator


class DepthModelPackager:
    """build/models/release/depth_anything_3_small_<precision>.zip: the exported model of `folder`,
    its manifest and its license text. The same export gives the same bytes on every run."""

    kLicense = Repository.kRoot / "licenses" / "models" / "depth-anything-3_LICENSE-2.0.txt"
    kOutputDir = DepthAnythingGenerator.kModelsDir / "release"
    kTimestamp = (1980, 1, 1, 0, 0, 0)

    @staticmethod
    def Run(folder: pathlib.Path) -> pathlib.Path:
        # The checkout decides the line endings of the license text; the package has LF.
        contents = {
            DepthAnythingGenerator.kOnnxFile:
                (folder / DepthAnythingGenerator.kOnnxFile).read_bytes(),
            DepthAnythingGenerator.kManifestName:
                (folder / DepthAnythingGenerator.kManifestName).read_bytes(),
            "LICENSE.txt": DepthModelPackager.kLicense.read_bytes().replace(b"\r\n", b"\n"),
        }
        DepthModelPackager.kOutputDir.mkdir(parents=True, exist_ok=True)
        package = DepthModelPackager.kOutputDir / (
            f"{DepthAnythingGenerator.kModelId}_{DepthAnythingGenerator.kPrecision}.zip")
        with zipfile.ZipFile(package, "w") as archive:
            for name, data in contents.items():
                entry = zipfile.ZipInfo(name, DepthModelPackager.kTimestamp)
                entry.compress_type = zipfile.ZIP_DEFLATED
                entry.create_system = 3  # Unix, so that the permissions below count everywhere
                entry.external_attr = 0o644 << 16
                archive.writestr(entry, data)
        return package
