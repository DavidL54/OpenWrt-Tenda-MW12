#!/usr/bin/env python3
"""Cross-compile components into a new directory; no install or device access."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--kernel-dir', required=True, type=Path,
                   help='Writable scratch copy of the prepared kernel build')
    p.add_argument('--backports-dir', required=True, type=Path)
    p.add_argument('--cross-compile', required=True, help='Absolute compiler prefix')
    p.add_argument('--staging-dir', required=True, type=Path)
    p.add_argument('--output', required=True, type=Path)
    p.add_argument('--usb-block', choices=('252', '254'), default='252')
    p.add_argument('--pcie-source', type=Path, help='Tree produced by prepare_pcie.py')
    p.add_argument('-j', '--jobs', type=int, default=2)
    a = p.parse_args()
    if a.jobs < 1 or a.jobs > 64:
        p.error('jobs must be between 1 and 64')
    a.output = a.output.resolve()
    a.kernel_dir = a.kernel_dir.resolve()
    a.backports_dir = a.backports_dir.resolve()
    if a.output.exists():
        p.error('output must be a new directory')
    for path in (a.output, a.kernel_dir, a.backports_dir, Path(a.cross_compile)):
        if any(c.isspace() for c in str(path)):
            p.error('Kbuild paths must not contain whitespace')
    if a.pcie_source and not (a.pcie_source / 'driver/Kbuild').is_file():
        p.error('PCIe source must be fully prepared before building')
    symbols = a.backports_dir / 'Module.symvers'
    if not symbols.is_file():
        symbols = a.backports_dir / 'Module.symvers.tmp'
    for path in (a.kernel_dir / 'Module.symvers', symbols,
                 a.backports_dir / 'backport-include/backport/autoconf.h',
                 Path(a.cross_compile + 'gcc')):
        if not path.is_file():
            p.error('Prepared build dependency missing: ' + str(path))
    a.output.mkdir(parents=True)
    usb = a.output / 'usb'
    shutil.copytree(ROOT / 'drivers/rtl8xxxu', usb)
    if a.usb_block == '254':
        path = usb / '8192f.c'
        source = path.read_text()
        if source.count('.writeN_block_size = 252,') != 1:
            raise ValueError('Unexpected USB source profile')
        path.write_text(source.replace('.writeN_block_size = 252,',
                                       '.writeN_block_size = 254,'))
    env = dict(os.environ, STAGING_DIR=str(a.staging_dir.resolve()), LC_ALL='C',
               PATH=str(Path(a.cross_compile).parent) + os.pathsep + os.environ['PATH'],
               KBUILD_BUILD_USER='builder', KBUILD_BUILD_HOST='openwrt-build',
               KBUILD_BUILD_TIMESTAMP='Wed Dec 2 00:00:00 UTC 2026')
    bp = a.backports_dir
    flags = ' '.join([f'-I{bp}/{name}' for name in
                      ('backport-include', 'backport-include/uapi', 'include', 'include/uapi')])
    flags += f' -include {bp}/backport-include/backport/backport.h -DCPTCFG_VERSION="7.2"'
    common = ['make', '-C', str(a.kernel_dir), 'ARCH=mips',
              'CROSS_COMPILE=' + a.cross_compile, '-j' + str(a.jobs)]

    def build(name, folder, extra):
        with (a.output / (name + '.log')).open('wb') as log:
            subprocess.run(common + ['M=' + str(folder)] + extra + ['modules'],
                           env=env, stdout=log, stderr=subprocess.STDOUT, check=True)

    wifi = ['NOSTDINC_FLAGS=' + flags, 'KBUILD_EXTRA_SYMBOLS=' + str(symbols)]
    build('usb', usb, wifi + ['CPTCFG_RTL8XXXU=m'])
    board = a.output / 'board'
    shutil.copytree(ROOT / 'drivers/board', board,
                    ignore=shutil.ignore_patterns('test_*', 'build-tests', '__pycache__'))
    build('board', board, [])
    if a.pcie_source:
        pcie = a.output / 'pcie'
        shutil.copytree(a.pcie_source.resolve() / 'driver', pcie,
                        ignore=shutil.ignore_patterns('*.ko', '*.o', '.*.cmd', '*.mod*',
                                                     'Module.symvers', 'modules.order'))
        build('pcie', pcie, wifi + ['KCFLAGS=-Wno-error'])
    # Local paths/logs stay in the ignored output directory, never in the release.
    modules = {str(path.relative_to(a.output)): hashlib.sha256(path.read_bytes()).hexdigest()
               for path in a.output.rglob('*.ko')}
    (a.output / 'modules.sha256.json').write_text(json.dumps(modules, indent=2) + '\n')
    print(json.dumps({'status': 'compiled', 'modules': len(modules),
                      'hardware_tested': False, 'installable_firmware': False}))


if __name__ == '__main__':
    main()
