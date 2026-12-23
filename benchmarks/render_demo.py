"""Compose an MP4 from actual Vulkan renders, stored RGB targets and projected 3D points."""
import argparse
import json
import os
import subprocess
import sys
from pathlib import Path

os.environ['OPENBLAS_NUM_THREADS'] = '1'
import cv2
import numpy as np
from PIL import Image, ImageDraw, ImageFont

from scene import cameras, orbit, points

FPS, FRAMES = 24, 288
INK = '#10191e'
WHITE = '#f4f6f5'
GREY = '#a6b8be'
MINT = '#89edba'
# Pillow searches the font folders of the system. The published videos use the Windows fonts.
if sys.platform == 'win32':
    RENDERER = 'phase_render.exe'
    FONTS = {'regular': 'segoeui.ttf', 'bold': 'segoeuib.ttf', 'mono': 'consola.ttf'}
else:
    RENDERER = 'phase_render'
    FONTS = {'regular': 'DejaVuSans.ttf', 'bold': 'DejaVuSans-Bold.ttf', 'mono': 'DejaVuSansMono.ttf'}


def label(draw, xy, value, size, color=WHITE, weight='regular', anchor='la'):
    font = ImageFont.truetype(FONTS[weight], size)
    draw.text(xy, str(value), font=font, fill=color, anchor=anchor)


def base(scene, section, caption):
    canvas = Image.new('RGB', (1280, 720), INK)
    draw = ImageDraw.Draw(canvas)
    label(draw, (36, 13), 'phase_reconstruction', 21, MINT, 'bold')
    label(draw, (1244, 16), f'Mip-NeRF 360   /   {scene.title()}', 18, GREY, anchor='ra')
    label(draw, (36, 672), section, 21, WHITE, 'bold')
    label(draw, (1244, 677), caption, 17, GREY, 'mono', 'ra')
    return canvas


def load(path):
    with Image.open(path) as image:
        return image.convert('RGB')


def fit(image, w, h):
    scale = min(w / image.width, h / image.height)
    return image.resize((round(image.width * scale), round(image.height * scale)), Image.Resampling.LANCZOS)


def center(canvas, image, cx=640, cy=355):
    canvas.paste(image, (cx - image.width//2, cy - image.height//2))


def colored_cloud(path):
    with path.open('rb') as stream:
        for line in stream:
            if line.strip() == b'end_header':
                break
        cloud = np.fromfile(stream, dtype=[('p', '<f4', 3), ('rgb', 'u1', 3)])
    return cloud['p'].copy(), cloud['rgb'].copy()


def project(xyz, rgb, pose, intrinsics, shape, radius):
    fx, fy, cx, cy = intrinsics
    w, h = shape
    rot = pose[:9].reshape(3, 3).astype('f')
    x, y, z = (xyz @ rot.T - rot @ pose[9:].astype('f')).T
    eligible = (z > 0.001) & (x*fx >= -cx*z) & (x*fx < (w-cx)*z) & (y*fy >= -cy*z) & (y*fy < (h-cy)*z)
    z = z[eligible].astype(np.float32)
    u = ((fx*x[eligible]/z + cx)*2).astype(int).clip(0, 2*w-1)
    v = ((fy*y[eligible]/z + cy)*2).astype(int).clip(0, 2*h-1)
    indices = v*(2*w) + u
    depth = np.full(w*h*4, np.inf, 'f')
    np.minimum.at(depth, indices, z)
    front = depth[indices] == z
    pixels = np.zeros((4*h*w, 3), 'uint8')
    pixels[indices[front]] = rgb[eligible][front]
    raster = pixels.reshape(2*h, 2*w, 3)
    raster = cv2.dilate(raster, cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (radius, radius)))
    raster = cv2.resize(raster, (w, h), interpolation=cv2.INTER_AREA)
    raster[raster.max(axis=2) == 0] = (10, 18, 22)
    return Image.fromarray(raster)


def comparison(scene, folder, run, idx, names):
    canvas = base(scene, '05   /   Held-out view', f"{names[idx].removesuffix('.png')}    /    {run['holdout']:.0f} evaluation views")
    draw = ImageDraw.Draw(canvas)
    for i, (filename, title) in enumerate([('reference', 'Undistorted photograph'), ('prediction', 'Gaussian render')]):
        x = 328 + i*624
        label(draw, (x-304, 93), title, 25, MINT if i else WHITE, 'bold')
        center(canvas, fit(load(folder / f'{filename}-{idx}.png'), 608, 410), x, 341)
    label(draw, (640, 571), f"Holdout mean     {run['psnr']:.2f} dB PSNR      /      {run['ssim']:.3f} SSIM",
          23, WHITE, 'mono', 'ma')
    return canvas


def route_map(sparse, path):
    recovered = np.array([pose[3][:2] for pose in cameras(sparse)])
    route = path[:, 9:11]
    origin = (recovered.min(0) + recovered.max(0))/2
    factor = 111 / abs(recovered - origin).max() / 2
    to_map = lambda xy: (xy - origin)*[factor, -factor] + [85, 131]
    view = Image.new('RGB', (165, 245), INK)
    draw = ImageDraw.Draw(view)
    label(draw, (85, 14), 'TOP VIEW', 16, MINT, 'mono', 'ma')
    for x, y in to_map(recovered):
        draw.ellipse((x-1.5, y-1.5, x+1.5, y+1.5), fill=GREY)
    draw.line([tuple(v) for v in to_map(route)], fill='#49866e', width=2)
    label(draw, (85, 201), f'{len(recovered)} poses', 15, GREY, 'mono', 'ma')
    return view, to_map(route)


def place_map(canvas, route, i):
    view, locations = route
    canvas.paste(view, (0, 223))
    x, y = locations[i]
    y += 223
    ImageDraw.Draw(canvas).ellipse((x-5, y-5, x+5, y+5), fill=MINT, outline=WHITE)


def movie(scene, run_dir, path, folder, assets, run):
    names = (folder / 'views.txt').read_text().splitlines()
    held = (run_dir / 'holdout.txt').read_text().splitlines()
    if [n.removesuffix('.png') for n in names] != held:
        raise ValueError('View order differs from the benchmark')
    intrinsics = np.loadtxt(folder / 'intrinsics.txt')
    reference = load(folder / 'reference-0.png')
    shape = reference.size
    canvas = base(scene, '01   /   Input photographs', 'Full capture    /    No supplied camera poses')
    draw = ImageDraw.Draw(canvas)
    label(draw, (44, 125), 'RECONSTRUCTION   /   VULKAN', 18, MINT, 'mono')
    label(draw, (40, 177), scene.title(), 68, WHITE, 'bold')
    for row, (name, value) in enumerate([
            ('Input photos', run['images']), ('Registered', int(run['registered'])),
            ('Training views', int(run['training'])), ('Held-out views', len(names))]):
        y = 340 + 53*row
        label(draw, (46, y), name, 21, GREY)
        label(draw, (385, y), value, 24, WHITE, 'mono', 'ra')
    for i in range(3):
        image = load(run_dir / 'dataset/images' / names[i*len(names)//3])
        center(canvas, fit(image, 820, 570), 836, 356)
        for _ in range(FPS):
            yield canvas

    sparse = run_dir / 'dataset/sfm/sparse'
    route = route_map(sparse, path)
    _, xyz, colors = points(sparse)
    for j, title in enumerate(['02   /   Sparse reconstruction', '03   /   Depth fusion']):
        if j:
            xyz, colors = colored_cloud(run_dir / 'dense_points.ply')
        for i, pos in enumerate(path[::2][:2*FPS]):
            canvas = base(scene, title, f'{len(xyz):,} points    /    Projected 3D samples')
            center(canvas, fit(project(xyz, colors, pos, intrinsics, shape, 3 if j else 5), 1050, 598))
            place_map(canvas, route, i*2)
            yield canvas

    for i in range(FRAMES):
        canvas = base(scene, '04   /   Novel views', f"{run['gaussians']:,.0f} Gaussians    /    5,000 iterations")
        center(canvas, fit(load(folder / f'frame-{i}.jpg'), 1050, 598))
        draw = ImageDraw.Draw(canvas)
        place_map(canvas, route, i)
        draw.line((36, 712, 36 + 1208 * (i+1)/FRAMES, 712), fill=MINT, width=3)
        yield canvas

    for i in [0, len(names)//2]:
        pair = comparison(scene, folder, run, i, names)
        if i == 0:
            pair.save(assets / f'{scene}-comparison.jpg', quality=94)
        for _ in range(3*FPS):
            yield pair


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('run_dir', type=Path)
    parser.add_argument('--assets', type=Path, default=Path('docs/assets'))
    parser.add_argument('--renderer', type=Path, default=Path('build/Release') / RENDERER)
    parser.add_argument('--reuse-frames', action='store_true')
    args = parser.parse_args()
    run = json.loads((args.run_dir / 'metrics.json').read_text())
    scene = run['scene']
    folder = args.run_dir / 'frames'
    folder.mkdir(exist_ok=True)
    args.assets.mkdir(parents=True, exist_ok=True)
    path = orbit(args.run_dir / 'dataset/sfm/sparse', FRAMES)
    np.savetxt(folder / 'path.txt', path)
    if not args.reuse_frames:
        subprocess.run([args.renderer, args.run_dir, folder / 'path.txt', folder], check=True)
    movie_path = args.assets / f'{scene}.mp4'
    command = ['ffmpeg', '-loglevel', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgb24',
               '-s', '1280x720', '-r', str(FPS), '-i', '-', '-c:v', 'libx264', '-preset', 'fast',
               '-crf', '19', '-pix_fmt', 'yuv420p', '-movflags', '+faststart', movie_path]
    with subprocess.Popen(command, stdin=subprocess.PIPE) as ffmpeg:
        for frame in movie(scene, args.run_dir, path, folder, args.assets, run):
            ffmpeg.stdin.write(frame.tobytes())
        ffmpeg.stdin.close()
        if ffmpeg.wait():
            raise RuntimeError('Encoding failed')
    preview = [fit(load(folder / f'frame-{i}.jpg'), 480, 320) for i in range(0, FRAMES, 4)]
    preview[0].save(args.assets / f'{scene}.webp', save_all=True, append_images=preview[1:],
                    quality=75, duration=100, loop=0, method=4)
    print(movie_path, movie_path.stat().st_size)


if __name__ == '__main__':
    main()
