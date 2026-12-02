# SPDX-License-Identifier: GPL-2.0-only
import contextlib
import importlib.util
import io
from pathlib import Path
import subprocess
import tempfile
import unittest

spec = importlib.util.spec_from_file_location('publication', Path(__file__).resolve().parents[1] / 'scripts/check_publication.py')
publication = importlib.util.module_from_spec(spec)
spec.loader.exec_module(publication)


class PublicationTests(unittest.TestCase):
    def test_allowed_and_sensitive_files(self):
        previous = publication.ROOT
        try:
            with tempfile.TemporaryDirectory(prefix='mw12-publication-test-') as name:
                root = Path(name)
                subprocess.run(['git', 'init', '-q', str(root)], check=True)
                publication.ROOT = root
                (root / 'safe.txt').write_text('Public source\n')
                with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
                    self.assertEqual(publication.check(), 0)
                    forbidden = [b'-----BEGIN ' + b'PRIVATE KEY-----',
                                 ('/'.join(('', 'home', 'example', 'project')) + '/').encode(),
                                 '.'.join(map(str, (10, 23, 45, 67))).encode()]
                    for body in forbidden:
                        (root / 'unsafe.txt').write_bytes(body)
                        self.assertEqual(publication.check(), 1)
                    (root / 'unsafe.txt').unlink()
                    (root / 'private').mkdir()
                    (root / 'private' / 'state.txt').write_text('device state')
                    self.assertEqual(publication.check(), 1)
                    (root / 'private' / 'state.txt').unlink()
                    (root / 'link.txt').symlink_to(root / 'safe.txt')
                    self.assertEqual(publication.check(), 1)
        finally:
            publication.ROOT = previous


if __name__ == '__main__':
    unittest.main()
