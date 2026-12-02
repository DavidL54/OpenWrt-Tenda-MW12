#!/usr/bin/env python3
"""Check every tracked or publishable untracked file, without printing its data."""
import re
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
FORBIDDEN_SUFFIXES = {'.bin', '.img', '.ko', '.elf', '.pem', '.key', '.pub',
                      '.tgz', '.zip', '.pcap', '.pcapng', '.har', '.log', '.o'}
FORBIDDEN_DIRS = {'private', 'sauvegardes', 'logs', 'out', 'dist', '__pycache__'}


def check():
    names = set(subprocess.check_output(['git', 'ls-files', '-z', '--cached',
                 '--others', '--exclude-standard'], cwd=ROOT).decode().split('\0')) - {''}
    issues = []
    rules = {
        'private-key': rb'-----BEGIN (?:OPENSSH |RSA |EC |DSA )?PRIVATE KEY-----',
        'SSH-key': rb'(?:ssh-ed25519|ssh-rsa|ecdsa-sha2-nistp256) [A-Za-z0-9+/]{30,}',
        'local-home': rb'(?:/home/|/Users/)[A-Za-z0-9_.-]+/',
        'GitHub-token': rb'(?:gh[pousr]_[A-Za-z0-9_]{20,}|github_pat_[A-Za-z0-9_]{20,})',
        'private-IP': rb'(?<![\w.])(?:10\.\d{1,3}\.\d{1,3}\.\d{1,3}|192\.168\.\d{1,3}\.\d{1,3}|172\.(?:1[6-9]|2\d|3[01])\.\d{1,3}\.\d{1,3})(?![\w.])',
    }
    for name in sorted(names):
        path = ROOT / name
        if path.is_symlink() or not path.is_file():
            issues.append((name, 'non-regular-file')); continue
        if path.suffix.lower() in FORBIDDEN_SUFFIXES or FORBIDDEN_DIRS & set(Path(name).parts):
            issues.append((name, 'private-or-binary-path')); continue
        body = path.read_bytes()
        if b'\0' in body:
            issues.append((name, 'binary-content'))
        for rule, pattern in rules.items():
            if re.search(pattern, body):
                issues.append((name, rule))
    for name, rule in issues:
        print(name + ': ' + rule, file=sys.stderr)
    if issues:
        return 1
    print(f'Publication scan passed: {len(names)} text files; no detected private key, local home path or private IPv4 address.')
    return 0


if __name__ == '__main__':
    sys.exit(check())
