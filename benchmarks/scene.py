"""Read Phase's binary sparse model and fit a smooth orbit to its camera centers."""
import struct
import numpy as np
from scipy.spatial.transform import Rotation


def read(stream, fmt):
    return struct.unpack('<' + fmt, stream.read(struct.calcsize('<' + fmt)))


def cameras(sparse):
    with (sparse / 'images.bin').open('rb') as f:
        poses = []
        for _ in range(read(f, 'Q')[0]):
            image, *qt, camera = read(f, 'I7dI')
            name = bytearray()
            while True:
                byte = f.read(1)
                if not byte:
                    raise ValueError('Incomplete image name')
                if byte == b'\0':
                    break
                name.extend(byte)
            n, = read(f, 'Q')
            xy = np.fromfile(f, dtype=[('uv', '<f8', (2,)), ('id', '<u8')], count=n)
            r = Rotation.from_quat(qt[1:4] + qt[:1]).as_matrix()
            poses.append((name.decode(), image, r, -r.T @ qt[4:], xy))
    return sorted(poses)


def points(sparse):
    data = (sparse / 'points3D.bin').read_bytes()
    n, = struct.unpack_from('<Q', data)
    offset = 8
    xyz = np.empty((n, 3))
    rgb = np.empty((n, 3), np.uint8)
    ids = np.empty(n, np.uint64)
    for i in range(n):
        entry = struct.unpack_from('<Q3d3BdQ', data, offset)
        ids[i], xyz[i], rgb[i] = entry[0], entry[1:4], entry[4:7]
        offset += 51 + entry[8]*8
    if offset != len(data) or not np.all(np.diff(ids.astype(np.int64)) > 0):
        raise ValueError('Unexpected point index')
    return ids, xyz, rgb


def reprojection(sparse):
    with (sparse / 'cameras.bin').open('rb') as f:
        count, _, kind, _, _, focal, cx, cy, k = read(f, 'QIiQQ4d')
        if count != 1 or kind != 2:
            raise ValueError('Expected a single simple radial camera')
    ids, xyz, _ = points(sparse)
    errors = []
    for _, _, r, center, xy in cameras(sparse):
        idx = np.searchsorted(ids, xy['id'])
        if not np.array_equal(ids[idx], xy['id']):
            raise ValueError('Invalid point indices')
        p = (xyz[idx] - center) @ r.T
        uv = p[:, :2] / p[:, 2:]
        prediction = [cx, cy] + focal * uv * (1 + k * (uv**2).sum(axis=1, keepdims=True))
        errors.append(np.linalg.norm(prediction - xy['uv'], axis=1))
    values = np.concatenate(errors)
    return {'observations': len(values), 'median_reprojection_px': float(np.median(values)),
            'mean_reprojection_px': float(values.mean())}


def orbit(sparse, count):
    poses = cameras(sparse)
    centers = np.array([p[3] for p in poses])
    axes = np.array([p[2][2] for p in poses])
    # Least-squares intersection of the optical axes in the world-up frame.
    planes = np.eye(3) - axes[:, :, None] * axes[:, None, :]
    target = np.linalg.solve(planes.sum(0), np.einsum('kij,kj->i', planes, centers))
    v = centers - target
    radius = np.linalg.norm(v[:, :2], axis=1)
    angle = np.arctan2(v[:, 1], v[:, 0])
    elevation = np.arctan2(v[:, 2], radius)
    az = angle[0] + np.arange(count) * (2 * np.pi / count)
    # Smooth circular interpolation, retaining the capture's variation in distance and height.
    weights = np.exp(9 * (np.cos(az[:, None] - angle) - 1))
    weights /= weights.sum(axis=1, keepdims=True)
    length = 0.95 * (weights @ np.linalg.norm(v, axis=1))
    el = weights @ elevation + 0.07 * np.sin(az - az[0])
    offset = np.column_stack((np.cos(az)*np.cos(el), np.sin(az)*np.cos(el), np.sin(el)))
    right = np.column_stack((-np.sin(az), np.cos(az), np.zeros(count)))
    rotations = np.stack((right, np.cross(-offset, right), -offset), axis=1)
    return np.column_stack((rotations.reshape(count, 9), target + length[:, None]*offset))
