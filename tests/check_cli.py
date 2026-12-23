"""Exercise CLI contracts. Pass --photos for the optional GPU and depth model test."""
import argparse
from pathlib import Path
import struct
import subprocess
import tempfile


def invoke(executable, *args, expected=0):
    result = subprocess.run([executable, *args], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    output = result.stdout.decode("utf-8", errors="replace")
    if result.returncode != expected:
        raise AssertionError(f"{args}: expected exit {expected}, got {result.returncode}\n{output}")
    return output


def jpeg_size(path):
    data = path.read_bytes()
    assert data[:2] == b"\xff\xd8"
    offset = 2
    while offset < len(data) and data[offset] == 0xFF:
        marker, length = struct.unpack_from(">BH", data, offset + 1)
        if marker in (0xC0, 0xC1, 0xC2):
            height, width = struct.unpack_from(">HH", data, offset + 5)
            return width, height
        offset += length + 2
    raise AssertionError(f"Missing JPEG frame header in {path}")


def check_video(executable, encoder, root):
    for source, limit, expected in [
        ("1280x720", None, (800, 450)),
        ("1280x720", 0, (800, 450)),
        ("1280x720", 4096, (800, 450)),
        ("1280x720", 640, (640, 360)),
        ("320x180", 800, (320, 180)),
    ]:
        video = root / f"{source}.mp4"
        if not video.exists():
            subprocess.run([encoder, "-v", "error", "-f", "lavfi", "-i",
                            f"testsrc2=size={source}:rate=10", "-frames:v", "6",
                            "-c:v", "mpeg4", video], check=True)
        out = root / str(limit)
        for folder in ["decoded", "keyframes"]:
            (out / folder).mkdir(parents=True)
            (out / folder / "keep.txt").write_text("keep")
        flags = [] if limit is None else ["--video-max-long-side", str(limit)]
        invoke(executable, "extract", "--video", video, "--out", out, "--fps", "5",
               "--all-frames", *flags)
        files = sorted((out / "decoded").glob("*.jpg"))
        assert [p.name for p in files] == [f"frame_{i:06}.jpg" for i in (0, 2, 4)], files
        assert all(jpeg_size(p) == expected for p in files)
        assert not list((out / "keyframes").glob("*.jpg"))
        for folder in ["decoded", "keyframes"]:
            assert (out / folder / "keep.txt").read_text() == "keep"
    selected = root / "selected"
    invoke(executable, "extract", "--video", root / "1280x720.mp4", "--out", selected)
    frames = list((selected / "keyframes").glob("*.jpg"))
    assert frames and all(jpeg_size(p) == (800, 450) for p in frames)
    assert not (selected / "decoded").exists()


def check_dataset(dataset):
    sparse = dataset / "sfm" / "sparse"
    root = dataset / (dataset / "image_root.txt").read_text(encoding="utf-8").strip()
    cameras = (sparse / "cameras.bin").read_bytes()
    count, camera_id, _, width, height = struct.unpack_from("<QIiQQ", cameras)
    assert count == 1 and 0 < max(width, height) <= 800
    observations = {}
    with (sparse / "images.bin").open("rb") as poses:
        for _ in range(struct.unpack("<Q", poses.read(8))[0]):
            image_id, *_, camera = struct.unpack("<I7dI", poses.read(64))
            assert camera == camera_id
            name = bytearray()
            while True:
                char = poses.read(1)
                assert char, "Truncated image name"
                if char == b"\0":
                    break
                name.extend(char)
            with (root / name.decode()).open("rb") as image:
                header = image.read(24)
                assert header.startswith(b"\x89PNG") and struct.unpack(">II", header[16:]) == (width, height)
            for slot in range(struct.unpack("<Q", poses.read(8))[0]):
                observations[image_id, slot] = struct.unpack("<ddQ", poses.read(24))[2]
    with (sparse / "points3D.bin").open("rb") as points:
        count = struct.unpack("<Q", points.read(8))[0]
        assert count > 0
        for _ in range(count):
            point_id, *_, length = struct.unpack("<Q3d3BdQ", points.read(51))
            assert length >= 2
            for _ in range(length):
                assert observations.pop(struct.unpack("<II", points.read(8))) == point_id
    assert not observations


def check_reconstruction(executable, photos, root):
    # Use overlapping same-camera photos and the packaged depth model.
    dataset = root / "poses"
    invoke(executable, "sfm", "--images", photos, "--out", dataset)
    moved = dataset.rename(root / "relocated")
    check_dataset(moved)
    points = root / "points.ply"
    invoke(executable, "depth", "--dataset", moved, "--out", points)
    trained = root / "trained.ply"
    invoke(executable, "train", "--dataset", moved, "--init", points, "--quality", "draft",
           "--out", trained)
    run = root / "run"
    invoke(executable, "run", "--images", photos, "--out", run, "--quality", "draft")
    check_dataset(run / "dataset")
    for path in (points, trained, run / "dense_points.ply", run / "splats.ply"):
        with path.open("rb") as ply:
            header = ply.read(2048).split(b"end_header")[0]
            assert header.startswith(b"ply\n")
            assert int(header.split(b"element vertex ")[1].split()[0]) > 0
            if path in (points, run / "dense_points.ply"):
                assert b"comment phase_point_spacing " in header


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("executable", type=Path)
    parser.add_argument("--encoder", type=Path)
    parser.add_argument("--photos", type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as temporary:
        root = Path(temporary)
        help_text = invoke(args.executable, "help")
        assert "800" in help_text and "sequential" in help_text
        for command in ["extract", "sfm", "depth", "train", "run"]:
            assert command in help_text
            invoke(args.executable, command, expected=2)
        for limit in ["-1", "1.5", "2147483648"]:
            invoke(args.executable, "extract", "--video", "missing", "--out", root,
                   "--video-max-long-side", limit, expected=2)
        invoke(args.executable, "depth", "--dataset", root, "--out", root / "points.ply",
               expected=1)
        invoke(args.executable, "extract", "--video", root / "missing", "--out", root, expected=1)
        if args.encoder:
            check_video(args.executable, args.encoder, root)
        if args.photos:
            check_reconstruction(args.executable, args.photos, root)


if __name__ == "__main__":
    main()
