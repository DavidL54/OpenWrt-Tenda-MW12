#!/usr/bin/env python3
"""Reconstruct one PCIe source profile from the pinned public vendor commit."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import shutil
import subprocess
import tarfile

ROOT = Path(__file__).resolve().parents[1]


def prepare(vendor, output, profile, vendor_tree=None):
    lock = json.loads((ROOT / 'sources.lock.json').read_text())
    source = lock['pcie_vendor']
    plan = lock['pcie_profiles'][profile]
    if output.exists():
        raise ValueError('Output must be a new directory')
    if any(c.isspace() for c in str(output.resolve())):
        raise ValueError('Kbuild output path must not contain whitespace')
    patch = ROOT / plan['patch']
    if hashlib.sha256(patch.read_bytes()).hexdigest() != plan['sha256']:
        raise ValueError('Patch checksum mismatch')
    if vendor_tree:
        # A materialized vendor directory works with an offline sparse clone.
        # Check every imported file before creating any output.
        for name, digest in lock['vendor_tree_sha256'].items():
            path = vendor_tree / Path(name).relative_to('driver')
            if path.is_symlink() or not path.is_file() or hashlib.sha256(path.read_bytes()).hexdigest() != digest:
                raise ValueError('Vendor file missing or modified: ' + name)
        output.mkdir(parents=True)
        for name in lock['vendor_tree_sha256']:
            dest = output / name
            dest.parent.mkdir(parents=True, exist_ok=True)
            original = vendor_tree / Path(name).relative_to('driver')
            shutil.copyfile(original, dest)
            dest.chmod(0o755 if original.stat().st_mode & 0o111 else 0o644)
    else:
        # git archive reads the specified commit, ignoring checkout changes.
        data = subprocess.check_output(['git', '-C', str(vendor), 'archive',
                                        source['commit'], source['subdirectory']], timeout=120)
        output.mkdir(parents=True)
        prefix = source['subdirectory'] + '/'
        with tarfile.open(fileobj=io.BytesIO(data)) as archive:
            for item in archive:
                if not item.name.startswith(prefix) or item.isdir():
                    continue
                relative = Path(item.name[len(prefix):])
                if not item.isfile() or relative.is_absolute() or '..' in relative.parts:
                    raise ValueError('Unexpected vendor archive member')
                dest = output / 'driver' / relative
                dest.parent.mkdir(parents=True, exist_ok=True)
                dest.write_bytes(archive.extractfile(item).read())
                dest.chmod(0o755 if item.mode & 0o111 else 0o644)
    for name, hashes in plan['changed_files'].items():
        path = output / name
        digest = hashlib.sha256(path.read_bytes()).hexdigest() if path.exists() else None
        if digest != hashes['before']:
            raise ValueError('Unexpected vendor baseline: ' + name)
    subprocess.run(['git', 'apply', '--check', str(patch)], cwd=output, check=True)
    subprocess.run(['git', 'apply', str(patch)], cwd=output, check=True)
    for name, hashes in plan['changed_files'].items():
        if hashlib.sha256((output / name).read_bytes()).hexdigest() != hashes['after']:
            raise ValueError('Patched source mismatch: ' + name)
    print('PCIe source prepared and verified: ' + profile)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument('--vendor', type=Path, help='Full public vendor Git repository')
    group.add_argument('--vendor-tree', type=Path, help='Unmodified rtl8192cd directory')
    parser.add_argument('--output', required=True, type=Path)
    parser.add_argument('--profile', choices=('low5', 'high5'), default='low5')
    args = parser.parse_args()
    prepare(args.vendor, args.output.resolve(), args.profile, args.vendor_tree)
