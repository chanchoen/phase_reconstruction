"""Validate benchmark files against the Mip-NeRF 360 archive without changing source data."""
from pathlib import Path
from zipfile import ZipFile
import argparse
import io
import shutil
import zlib
import requests
from requests.adapters import HTTPAdapter
from urllib3.util.retry import Retry


class Archive(io.RawIOBase):
    url = 'https://storage.googleapis.com/gresearch/refraw360/360_v2.zip'

    def __init__(self):
        self.session = requests.Session()
        self.session.mount('https://', HTTPAdapter(max_retries=Retry(total=4, backoff_factor=1)))
        r = self.session.head(self.url, timeout=30)
        r.raise_for_status()
        self.size = int(r.headers['Content-Length'])
        self.pos = 0
        self.begin = 0
        self.block = b''

    def seekable(self):
        return True

    def seek(self, offset, whence=0):
        self.pos = [0, self.pos, self.size][whence] + offset
        return self.pos

    def tell(self):
        return self.pos

    def read(self, n=-1):
        start = self.pos
        end = min(self.size, start+n) if n >= 0 else self.size
        if start >= end:
            return b''
        if start < self.begin or end > self.begin + len(self.block):
            last = min(self.size, max(end, start+8*1024*1024))-1
            r = self.session.get(self.url, headers={'Range': f'bytes={start}-{last}'},
                                 timeout=90, stream=True)
            if r.status_code != 206 or r.headers['Content-Range'] != f'bytes {start}-{last}/{self.size}':
                raise IOError(f'Unexpected range: {r.status_code} {r.headers}')
            self.block = r.content
            self.begin = start
        self.pos = end
        return self.block[start-self.begin:end-self.begin]


def valid(f, entry):
    return f.is_file() and f.stat().st_size == entry.file_size and zlib.crc32(f.read_bytes()) == entry.CRC


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    if args.output.resolve() == args.source.resolve():
        parser.error('Use a separate output directory')
    with ZipFile(Archive()) as archive:
        for scene in ['garden', 'kitchen']:
            entries = [e for e in archive.infolist() if not e.is_dir() and
                       Path(e.filename).parent in [Path(scene, 'images'), Path(scene, 'sparse/0')]]
            print(scene, len(entries), flush=True)
            for e in entries:
                src, dst = args.source / e.filename, args.output / e.filename
                dst.parent.mkdir(exist_ok=True, parents=True)
                if valid(dst, e):
                    continue
                if dst.exists():
                    raise FileExistsError(dst)
                if valid(src, e):
                    shutil.copyfile(src, dst)
                else:
                    print('restore', e.filename, flush=True)
                    dst.write_bytes(archive.read(e))
                if not valid(dst, e):
                    raise IOError(dst)
