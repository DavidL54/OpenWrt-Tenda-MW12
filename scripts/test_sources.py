#!/usr/bin/env python3
"""Run actual driver functions against host mocks, without device access."""
import json
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def function(source, name):
    start = re.search(r'^(?:static )?int\s*\n?' + name + r'\(', source, re.M)
    if start is None:
        raise ValueError('Function not found: ' + name)
    brace = source.index('{', start.start())
    depth = 1
    end = brace + 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[start.start():end]


def main():
    core = (ROOT / 'drivers/rtl8xxxu/core.c').read_text()
    with tempfile.TemporaryDirectory(prefix='mw12-source-tests-') as name:
        stage = Path(name)
        harness = stage / 'lifecycle.c'
        shutil.copyfile(ROOT / 'tests/gtk_lifecycle.c', harness)
        old = '\t\trtlvif->hw_key_idx = 0xff;\n\t\tclear_bit(key->hw_key_idx, priv->cam_map);'
        patch_start = core.index('\t\t/* Removing a station PTK')
        patch_end = core.index('\n\t\tclear_bit(key->hw_key_idx, priv->cam_map);', patch_start)
        negative = core[:patch_start] + '\t\trtlvif->hw_key_idx = 0xff;' + core[patch_end:]
        assert old in negative
        for label, body, expected in (('candidate', core, 0), ('negative', negative, 42)):
            tested = '\n'.join(function(body, name) for name in ('rtl8xxxu_get_free_sec_cam', 'rtl8xxxu_set_key'))
            (stage / (label + '.c')).write_text(tested + '\n')
            exe = stage / (label + '-test')
            subprocess.run(['cc', '-std=c11', '-O1', '-g', '-fsanitize=undefined',
                            '-DFUNCTIONS="' + label + '.c"', str(harness), '-o', str(exe)], check=True)
            result = subprocess.run([str(exe)], capture_output=True, text=True)
            if result.returncode != expected:
                raise RuntimeError(label + ' lifecycle test failed: ' + result.stderr)
            summary = json.loads(result.stdout.splitlines()[-1])
            assert summary['cases'] == 7 and summary['failed'] == (3 if expected else 0)
        reference = (ROOT / 'tests/mailbox_reference.c').read_text()
        pre = reference[:reference.index('/* Diagnostic counters')]
        support = core[core.index('/* Diagnostic counters'):core.index('#define USB_VENDOR_ID_REALTEK')]
        main_body = reference[reference.index('int main(void)'):]
        mailbox = stage / 'mailbox.c'
        mailbox.write_text(pre + support + '\n' + function(core, 'rtl8xxxu_gen2_h2c_cmd') + '\n' + main_body)
        subprocess.run(['cc', '-std=gnu11', '-O2', '-Wall', '-Wextra', '-Werror',
                        '-Wno-unused-parameter', '-Wno-sign-compare', str(mailbox),
                        '-o', str(stage / 'mailbox')], check=True)
        subprocess.run([str(stage / 'mailbox')], check=True)
        board = stage / 'board'
        shutil.copytree(ROOT / 'drivers/board', board,
                        ignore=shutil.ignore_patterns('build-tests', '__pycache__'))
        subprocess.run(['cc', '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror',
                        str(board / 'test_nor_policy.c'), '-o', str(stage / 'nor')], check=True)
        subprocess.run([str(stage / 'nor')], check=True)
        for script in ('test_nor_callbacks.py', 'test_restart_offline.py'):
            subprocess.run(['python3', str(board / script)], check=True)
    subprocess.run(['python3', '-m', 'unittest', 'discover', '-s', str(ROOT / 'tests'), '-p', 'test_*.py'], check=True)
    print('PASS: GTK lifecycle including negative control, 48 H2C cases, NOR fences/callbacks, restart mocks, factory CFG conversion. No hardware execution.')


if __name__ == '__main__':
    main()
