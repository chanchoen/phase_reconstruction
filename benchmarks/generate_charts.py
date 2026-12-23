"""Render the README benchmark card from measured medians, in both GitHub themes."""
import json
from html import escape
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / 'benchmarks/results'
ASSETS = ROOT / 'docs/assets'
SCENES = ('garden', 'kitchen')
# Panel, subtle border, primary/secondary/muted text and ember bars.
# https://chanchoen.github.io/PhaseTransition/assets/css/site.css
DARK = ('#18191C', '#2A2C31', '#ECEDEF', '#A9ADB5', '#8A8F99', '#F68C36', '#BC5B0E')
LIGHT = ('#FFFFFF', '#E5E6E9', '#16171A', '#4A4E56', '#636771', '#BC5B0E', '#9C4A0B')


def plot(rows, theme):
    panel, border, primary, secondary, muted, garden, kitchen = theme
    svg = [
        '<svg xmlns="http://www.w3.org/2000/svg" width="1024" height="526" viewBox="0 0 1024 526" '
        'role="img" aria-labelledby="title description">',
        '<title id="title">Phase reconstruction benchmark on Mip-NeRF 360</title>',
        '<desc id="description">Garden and Kitchen stage times on a shared scale, followed by '
        'total time, held-out image quality, Gaussian counts, peak memory and output size.</desc>',
        '<style>',
        'text { font-family: "IBM Plex Sans", system-ui, -apple-system, "Segoe UI", sans-serif }',
        '.mono { font-family: "IBM Plex Mono", "SFMono-Regular", "Cascadia Mono", Consolas, monospace }',
        '</style>',
        f'<rect x=".5" y=".5" width="1023" height="525" rx="14" fill="{panel}" stroke="{border}"/>',
    ]

    def text(x, y, value, size=16, fill=primary, weight=400, mono=False):
        css = ' class="mono"' if mono else ''
        svg.append(f'<text x="{x}" y="{y}"{css} fill="{fill}" font-size="{size}" '
                   f'font-weight="{weight}">{escape(str(value))}</text>')

    text(30, 43, 'Benchmark', 22, weight=600)
    scenes = '   ·   '.join(f"{name.title()} {row['images']} photos" for name, row in rows.items())
    text(174, 43, f'Mip-NeRF 360   ·   {scenes}', 16, secondary, mono=True)

    stages = [
        ('Pose Solve', 'Photo input, camera poses and export', 'pose_pipeline_s'),
        ('Depth Estimation', 'Depth fitting and multi-view fusion', 'depth_s'),
        ('Gaussian Splatting', f"Standard preset, {rows['garden']['iterations']:,} steps", 'train_s'),
    ]
    # One scale across all stages and both scenes, as in the official benchmark.
    longest = max(row[key] for row in rows.values() for _, _, key in stages)
    for i, (name, detail, key) in enumerate(stages):
        y = 89 + i * 80
        text(30, y, name, 18, weight=600)
        text(30, y + 25, detail, 15, muted)
        for j, (scene, row) in enumerate(rows.items()):
            baseline = y - 2 + j * 29
            width = 505 * row[key] / longest
            color = garden if scene == 'garden' else kitchen
            text(326, baseline, scene.title(), 16, secondary)
            svg.append(f'<rect x="403" y="{baseline-12}" width="{width:.2f}" height="12" '
                       f'rx="6" fill="{color}"/>')
            text(round(417 + width, 2), baseline, f"{row[key]:.1f} s", 18, weight=500, mono=True)

    svg.append(f'<path d="M30 305H994" stroke="{border}"/>')
    columns = [
        (138, 'Total time', 'wall_s', 1, '.1f', ' s'),
        (259, 'PSNR', 'psnr', 1, '.2f', ' dB'),
        (391, 'SSIM', 'ssim', 1, '.3f', ''),
        (484, 'Gaussians', 'gaussians', 1, ',.0f', ''),
        (613, 'Peak RAM', 'ram_bytes', 1e9, '.2f', ' GB'),
        (741, 'Peak GPU', 'dedicated_bytes', 1e9, '.2f', ' GB'),
        (868, 'PLY size', 'ply_bytes', 1e6, '.1f', ' MB'),
    ]
    text(30, 339, 'Scene', 16, muted)
    for x, label, *_ in columns:
        text(x, 339, label, 16, muted)
    for i, (scene, row) in enumerate(rows.items()):
        y = 374 + i * 34
        text(30, y, scene.title(), 16, secondary)
        for x, _, key, scale, fmt, unit in columns:
            text(x, y, f'{row[key]/scale:{fmt}}{unit}', 18, weight=500, mono=True)

    text(30, 460, 'Median of three runs per scene on Windows 11 with a GeForce RTX 4070 Laptop GPU (8 GB).', 16, muted)
    text(30, 487, 'Total time also includes startup, initialization, evaluation and file I/O.', 16, muted)
    return '\n'.join(svg + ['</svg>\n'])


if __name__ == '__main__':
    rows = {name: json.loads((DATA / f'{name}.json').read_text())['medians'] for name in SCENES}
    ASSETS.mkdir(parents=True, exist_ok=True)
    for filename, theme in [('performance.svg', DARK), ('performance-light.svg', LIGHT)]:
        (ASSETS / filename).write_bytes(plot(rows, theme).encode('utf-8'))
