"""Run one fresh process per measurement. Requires psutil. WDDM GPU memory on Windows."""
import argparse
import ctypes as c
import json
import re
import subprocess
import sys
import time
from pathlib import Path

import psutil

PROGRAM = 'phase_measure.exe' if sys.platform == 'win32' else 'phase_measure'


class Item(c.Structure):
    _fields_ = [('name', c.c_wchar_p), ('status', c.c_uint32), ('value', c.c_double)]


class DedicatedMemory:
    def __init__(self):
        self.dll = c.WinDLL('pdh')
        self.query = c.c_void_p()
        self.counter = c.c_void_p()
        key = r'\GPU Process Memory(*)\Dedicated Usage'
        if self.dll.PdhOpenQueryW(None, 0, c.byref(self.query)) or self.dll.PdhAddEnglishCounterW(
                self.query, key, 0, c.byref(self.counter)):
            raise RuntimeError('GPU memory counter unavailable')

    def sample(self, pid):
        self.dll.PdhCollectQueryData(self.query)
        size, count = c.c_uint32(), c.c_uint32()
        get = self.dll.PdhGetFormattedCounterArrayW
        args = self.counter, 0x200, c.byref(size), c.byref(count)
        get(*args, None)
        buf = c.create_string_buffer(size.value)
        if get(*args, buf):
            return 0
        items = c.cast(buf, c.POINTER(Item))
        return sum(int(i.value) for i in items[:count.value]
                   if i.status <= 1 and i.name.startswith(f'pid_{pid}_'))

    def close(self):
        self.dll.PdhCloseQuery(self.query)


def measure(args, scene, repeat):
    data = args.data / scene
    directory = args.work / scene / f'photos-{repeat}'
    directory.mkdir(parents=True, exist_ok=True)
    target = directory / 'metrics.json'
    if target.exists():
        return
    cmd = [args.exe, 'run', '--images', data / 'images', '--out', directory,
           '--quality', 'standard', '--holdout', '8']
    print(time.ctime(), directory, flush=True)
    log = directory / 'run.log'
    gpu = DedicatedMemory() if sys.platform == 'win32' else None
    ram = vram = 0
    with log.open('wb') as stream:
        start = time.perf_counter()
        with subprocess.Popen(cmd, stdout=stream, stderr=subprocess.STDOUT) as process:
            proc = psutil.Process(process.pid)
            while process.poll() is None:
                try:
                    mem = proc.memory_info()
                    ram = max(ram, getattr(mem, 'peak_wset', mem.rss))
                    if gpu:
                        vram = max(vram, gpu.sample(process.pid))
                except psutil.NoSuchProcess:
                    break
                time.sleep(0.2)
            code = process.wait()
        wall = time.perf_counter() - start
    if gpu:
        gpu.close()
    if code:
        raise RuntimeError(f'{directory}: exit {code}, see {log}')
    contents = log.read_text(encoding='utf8', errors='replace')
    result = {k: float(v) for k, v in re.findall(r'^metric (\w+) ([\d.e+-]+)', contents, re.M)}
    stages = {k: float(v) for k, v in re.findall(r'^  sfm (.*?): ([\d.e+-]+) s', contents, re.M)}
    if 'pipeline_s' not in result or not result.get('dense') or 'ssim' not in result:
        raise RuntimeError(f'Incomplete measurement in {log}')
    result.update(scene=scene, profile='photos', repeat=repeat, wall_s=round(wall, 3),
                  ram_bytes=ram, dedicated_bytes=vram or None, sfm_stages_s=stages,
                  images=len(list((data / 'images').glob('*'))),
                  ply_bytes=(directory / 'splats.ply').stat().st_size)
    result['point_budget'] = 200000
    pending = target.with_suffix('.tmp')
    pending.write_text(json.dumps(result, indent=2) + '\n')
    pending.replace(target)
    print(round(wall, 2), result['psnr'], result['ssim'], vram, flush=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('data', type=Path)
    parser.add_argument('--exe', type=Path, default=Path('build/Release') / PROGRAM)
    parser.add_argument('--work', type=Path, default=Path('build/bench'))
    parser.add_argument('--scenes', nargs='+', default=['garden', 'kitchen'], choices=['garden', 'kitchen'])
    args = parser.parse_args()
    for scene in args.scenes:
        for repeat in range(1, 4):
            measure(args, scene, repeat)
