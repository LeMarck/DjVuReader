import hashlib
import unittest
import zipfile
from pathlib import Path
from tempfile import TemporaryDirectory

from release import assemble, release_notes, validate_version


class ReleaseTests(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        (self.root / "CMakeLists.txt").write_text("project(DjVuReader VERSION 1.2.3 LANGUAGES CXX)")
        (self.root / "CHANGELOG.md").write_text("## 1.2.3 — Test\nCurrent\n## 1.2.2\nOld")
        (self.root / "CHANGELOG.en.md").write_text("## 1.2.3 — Test\nChanges\n## 1.2.2\nOld")
        screens = self.root / "docs/screenshots"
        screens.mkdir(parents=True)
        (screens / "reader.png").write_bytes(b"image")
        self.out = self.root / "release"
        self.out.mkdir()
        for suffix in ["-macOS-arm64.dmg", "-Windows-x64-Setup.exe", "-x86_64.AppImage"]:
            (self.out / ("DjVuReader-1.2.3" + suffix)).write_bytes(b"package")
        (self.out / "djvureader_1.2.3-1_amd64.deb").write_bytes(b"debian")
        with zipfile.ZipFile(self.out / "DjVuReader-1.2.3-Windows-x64.zip", "w") as z:
            z.writestr("DjVu Reader/DjVuReader.exe", b"exe")

    def test_manifest(self):
        assemble(self.root, "v1.2.3")
        body = (self.root / "release-notes.md").read_text()
        # Readers through 1.1.10 stop at the downloads heading.
        self.assertEqual(body.partition("\n## Скачать")[0].strip(), "Current")
        self.assertTrue(body.endswith("\n## What's new\n\nChanges\n"))
        self.assertNotIn("Old", body)
        lines = (self.out / "SHA256SUMS.txt").read_text().splitlines()
        self.assertEqual(len(lines), 6)
        for line in lines:
            checksum, name = line.split("  ")
            self.assertIn(name, body)
            self.assertEqual(checksum, hashlib.sha256((self.out / name).read_bytes()).hexdigest())

    def test_wrong_tag(self):
        for tag in ["v1.2.4", "v1.2.3-rc", "1.2.3"]:
            with self.assertRaises(ValueError):
                validate_version((self.root / "CMakeLists.txt").read_text(), tag)

    def test_missing_package(self):
        next(self.out.glob("*.deb")).unlink()
        with self.assertRaises(ValueError):
            assemble(self.root)

    def test_both_languages_required(self):
        for name in ("CHANGELOG.md", "CHANGELOG.en.md"):
            path = self.root / name
            original = path.read_text()
            for invalid in ("## 1.2.2\nOld", "## 1.2.3\n   \n"):
                with self.subTest(name=name, text=invalid), self.assertRaises(ValueError):
                    path.write_text(invalid)
                    assemble(self.root)
            path.write_text(original)

    def test_wrong_notes(self):
        for text in ["## 1.2.30\nOther", "## 1.2.3\n", "## 1.2.3\nA\n## 1.2.3\nB"]:
            with self.assertRaises(ValueError):
                release_notes(text, "1.2.3")

    def test_promote_preserves_artifacts_and_regenerates_notes(self):
        assemble(self.root)
        before = {p.name: p.read_bytes() for p in self.out.iterdir()}
        (self.root / "release-notes.md").write_text("stale")
        assemble(self.root, pr_run=555)
        self.assertEqual(before, {p.name: p.read_bytes() for p in self.out.iterdir()})
        notes = (self.root / "release-notes.md").read_text()
        self.assertIn("actions/runs/555", notes)
        self.assertTrue(notes.endswith("\n## What's new\n\nChanges\n"))
        self.assertNotIn("stale", notes)

    def test_promote_rejects_modified_package(self):
        assemble(self.root)
        next(self.out.glob("*.deb")).write_bytes(b"modified")
        with self.assertRaisesRegex(ValueError, "checksums"):
            assemble(self.root, pr_run=555)

    def test_promote_rejects_stale_screenshots(self):
        assemble(self.root)
        (self.root / "docs/screenshots/reader.png").write_bytes(b"different")
        with self.assertRaisesRegex(ValueError, "Screenshots"):
            assemble(self.root, pr_run=555)
