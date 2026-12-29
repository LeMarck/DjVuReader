"""Exercise the actual staging script without root privileges or an installed reader."""

import os
import subprocess
import tempfile
import unittest
from pathlib import Path


@unittest.skipUnless(os.name == "posix", "Unix staging script")
class DebianUpdate(unittest.TestCase):
    def stage(self, response, installed):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            payload = root / "Reader update.deb"
            payload.write_bytes(b"test package")
            script = (Path(__file__).parents[1] / "src/install.sh").read_text()
            commands = {
                "pkexec": 'printf "%s/%s/%s" "$1" "$2" "$3" > args; cat > received; exit ' + str(response),
                "dpkg-query": "echo " + installed,
                "djvureader": 'echo "$1" > started',
            }
            for name, body in commands.items():
                shim = root / name
                shim.write_text("#!/bin/sh\n" + body + "\n")
                shim.chmod(0o700)
                script = script.replace("/usr/bin/" + name, '"' + str(shim) + '"')
            result = subprocess.run(
                ["/bin/sh", "-c", script, "installer", "deb", str(payload), "", "1.1.4", "abc"],
                cwd=root,
                timeout=5,
            )
            self.assertEqual((root / "args").read_text(), "/usr/lib/djvureader/install-deb/abc/1.1.4")
            self.assertEqual((root / "received").read_bytes(), payload.read_bytes())
            if response or installed != "1.1.4-1":
                self.assertNotEqual(result.returncode, 0)
                self.assertFalse((root / "started").exists())
            else:
                self.assertEqual(result.returncode, 0)
                self.assertEqual((root / "started").read_text().strip(), "--check-tls")

    def test_approved(self):
        self.stage(0, "1.1.4-1")

    def test_cancelled(self):
        self.stage(126, "1.1.3-1")

    def test_old_version_remains(self):
        self.stage(0, "1.1.3-1")
