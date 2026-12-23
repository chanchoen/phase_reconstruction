"""Validate completed runs, aggregate stage medians and update both Markdown tables."""
import argparse
import json
from pathlib import Path
from statistics import median

from scene import reprojection

ROOT = Path(__file__).resolve().parents[1]
RESULTS = ROOT / 'benchmarks/results'
SCENES = ('garden', 'kitchen')


def aggregate(work, scene):
    rows = []
    for index in range(1, 4):
        directory = work / scene / f'photos-{index}'
        record = json.loads((directory / 'metrics.json').read_text())
        if record['scene'] != scene or record['profile'] != 'photos' or record['repeat'] != index:
            raise ValueError(f'Incorrect measurement: {directory}')
        if record['images'] != {'garden': 185, 'kitchen': 279}[scene]:
            raise ValueError(f'Unexpected capture size: {directory}')
        if (record['registered'] != record['images'] or
                record['training'] + record['holdout'] != record['registered'] or
                record['holdout'] != (record['registered'] + 7) // 8):
            raise ValueError(f'Check skipped views: {directory}')
        if record['iterations'] != 5000 or not record['dense'] or not record['sfm_stages_s']:
            raise ValueError(f'Unexpected pipeline settings: {directory}')
        # Trials recorded before the runner saved the default budget omit this field.
        record.setdefault('point_budget', 200000)
        record['added'] = record['initial'] - record['sparse']
        record.update(reprojection(directory / 'dataset/sfm/sparse'))
        record['sfm_s'] = sum(record['sfm_stages_s'].values())
        if not record['dedicated_bytes'] or record['ssim'] <= 0:
            raise ValueError(f'Missing metrics: {directory}')
        record['holdout_names'] = (directory / 'holdout.txt').read_text().splitlines()
        if len(record['holdout_names']) != record['holdout']:
            raise ValueError(f'Incomplete split: {directory}')
        for key, value in record.items():
            if isinstance(value, float):
                record[key] = int(value) if value.is_integer() else round(value, 6)
        rows.append(record)
    stats = {k: median(row[k] for row in rows) for k, val in rows[0].items()
             if isinstance(val, (int, float)) and k != 'repeat'}
    stats['wall_range_s'] = [min(row['wall_s'] for row in rows), max(row['wall_s'] for row in rows)]
    names = rows[0]['holdout_names']
    for row in rows:
        if row.pop('holdout_names') != names:
            raise ValueError(f'Inconsistent holdout names for {scene}')
    report = dict(scene=scene, medians=stats, holdout_names=names, trials=rows)
    (RESULTS / f'{scene}.json').write_text(json.dumps(report, indent=2) + '\n', newline='\n')
    return stats


def table(headers, rows):
    return '\n'.join(['| ' + ' | '.join(headers) + ' |',
                      '|:---|' + '---:|' * (len(headers)-1),
                      *['| ' + ' | '.join(row) + ' |' for row in rows]])


def replace(path, key, content):
    start, end = f'<!-- {key} -->', f'<!-- /{key} -->'
    text = path.read_text(encoding='utf-8')
    if start not in text or end not in text:
        raise ValueError(f'Missing {key} section in {path}')
    updated = text[:text.index(start)+len(start)] + '\n' + content + '\n' + text[text.index(end):]
    path.write_text(updated, encoding='utf-8', newline='\n')


def report(data):
    summary, poses, stages, times, external = [], [], [], [], []
    depth_counts = []
    for scene, p in data.items():
        name = scene.title()
        summary.append([name, f"{p['registered']} / {p['images']}", f"{p['width']} × {p['height']}",
                        f"{p['pose_pipeline_s']:.1f}", f"{p['depth_s']:.1f}", f"{p['train_s']:.1f}",
                        f"**{p['wall_s']:.1f}**", f"{p['psnr']:.2f}", f"{p['ssim']:.3f}"])
        poses.append([name, f"{p['sfm_s']:.2f}", f"{p['sparse']:,}", f"{p['observations']:,}",
                      f"{p['median_reprojection_px']:.3f}", f"{p['dense']:,}", f"{p['gaussians']:,}"])
        depth_counts.append([name, f"{p['point_budget']:,}", f"{p['sparse']:,}",
                             f"{p['dense']:,}", f"{p['added']:,}", f"{p['initial']:,}"])
        stages.append([name, f"{p['training']} / {p['holdout']}", f"{p['pose_pipeline_s']:.1f}",
                       f"{p['depth_s']:.1f}", f"{p['init_s']:.2f}", f"{p['train_s']:.1f}",
                       f"{p['evaluation_s']:.2f}", f"{p['wall_s']:.1f}"])
        lo, hi = p['wall_range_s']
        times.append([name, f"{lo:.1f}\u2013{hi:.1f}", f"{p['ram_bytes']/1e9:.2f}",
                      f"{p['dedicated_bytes']/1e9:.2f}", f"{p['ply_bytes']/1e6:.1f}"])
    refs = json.loads((RESULTS / 'references.json').read_text())
    for row in refs['gsplat']['rows']:
        external.append([row['scene'].title(), f"{row['iterations']:,}", f"{row['train_s']:,}",
                         f"{row['psnr']:.2f}", f"{row['ssim']:.3f}", f"{row['train_gb']:.2f}",
                         f"{row['gaussians_m']:.2f}M"])
    readme, doc = ROOT/'README.md', ROOT/'docs/benchmark.md'
    replace(readme, 'pipeline', table(['Scene', 'Registered', 'View size', 'Poses (s)', 'Depth (s)',
                                       'Train (s)', 'Total (s)', 'PSNR (dB)', 'SSIM'], summary))
    replace(readme, 'poses', table(['Scene', 'SfM (s)', 'Sparse points', 'Observations', 'Median error (px)',
                                    'Depth points', 'Gaussians'], poses))
    replace(readme, 'published', table(['gsplat', 'Steps', 'Train (s)', 'PSNR (dB)', 'SSIM', 'Train GB', 'Gaussians'], external))
    replace(doc, 'stages', table(['Run', 'Train / test', 'Input', 'Depth', 'Init', 'Train', 'Eval', 'Wall'], stages))
    replace(doc, 'selection', table(['Run', 'Budget', 'Sparse', 'Depth candidates', 'Added', 'Initial'], depth_counts))
    replace(doc, 'memory', table(['Run', 'Wall range (s)', 'RAM (GB)', 'Dedicated GPU (GB)', 'PLY (MB)'], times))


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--work', type=Path, default=ROOT / 'build/bench')
    args = parser.parse_args()
    report({s: aggregate(args.work, s) for s in SCENES})
