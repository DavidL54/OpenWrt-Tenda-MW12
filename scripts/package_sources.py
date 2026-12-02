#!/usr/bin/env python3
"""Package the reviewed text source set with normalized archive metadata."""
import gzip
import hashlib
import io
from pathlib import Path
import subprocess
import tarfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    subprocess.run(['python3', str(ROOT / 'scripts/check_publication.py')], check=True)
    names = sorted(set(subprocess.check_output(['git', 'ls-files', '-z', '--cached',
                    '--others', '--exclude-standard'], cwd=ROOT).decode().split('\0')) - {''})
    dest = ROOT / 'dist'
    dest.mkdir(exist_ok=True)
    path = dest / 'openwrt-mw12-gtk011-source-preview.tar.gz'
    with path.open('wb') as output:
        with gzip.GzipFile(fileobj=output, filename='', mode='wb', mtime=0) as compressed:
            with tarfile.open(fileobj=compressed, mode='w', format=tarfile.PAX_FORMAT) as archive:
                for name in names:
                    data = (ROOT / name).read_bytes()
                    info = tarfile.TarInfo('openwrt-mw12-source-preview/' + name)
                    info.size = len(data)
                    info.mode = 0o644
                    info.uid = info.gid = info.mtime = 0
                    info.uname = info.gname = ''
                    archive.addfile(info, io.BytesIO(data))
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    (dest / 'SHA256SUMS').write_text(digest + '  ' + path.name + '\n')
    print(f'Source archive created: {len(names)} files, {path.stat().st_size} bytes; normalized UID/GID, names and timestamps.')


if __name__ == '__main__':
    main()
