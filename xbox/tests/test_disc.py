"""Reject invalid disc inputs before fetching sources or changing local data."""
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'assets'))
from core_pack import pack


class DiscTest(unittest.TestCase):
    def test_unsupported_disc(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            cue = root/'game.cue'
            (root/'game.bin').write_bytes(b'truncated')
            for name, mode, reason in [
                ('game.bin', 'MODE2/2352', 'Unsupported disc'),
                ('../game.bin', 'MODE2/2352', 'single MODE2'),
                ('game.bin', 'MODE1/2048', 'single MODE2'),
            ]:
                with self.subTest(name=name, mode=mode):
                    cue.write_text(f'FILE "{name}" BINARY\n TRACK 01 {mode}\n INDEX 01 00:00:00\n')
                    with self.assertRaisesRegex(ValueError, reason):
                        pack(cue, root/'out')
                    self.assertFalse((root/'out').exists())


if __name__ == '__main__':
    unittest.main()
