import plistlib
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from check_macos import check


@unittest.skipUnless(sys.platform == "darwin", "requires Apple developer tools")
class DeploymentTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.app = Path(tmp.name) / "Test Reader.app"
        self.main = self.app / "Contents/MacOS/Reader"
        self.main.parent.mkdir(parents=True)
        (self.app / "Contents/Info.plist").write_bytes(
            plistlib.dumps(
                {
                    "LSMinimumSystemVersion": "14.4",
                    "CFBundleExecutable": "Reader",
                }
            )
        )
        self.compile(self.main, "arm64", "14.4")
        self.plugin = self.app / "Contents/PlugIns/example.dylib"
        self.plugin.parent.mkdir()

    def compile(self, path, arch, target):
        subprocess.run(
            [
                "clang",
                "-Wl,-headerpad_max_install_names",
                "-target",
                f"{arch}-apple-macos{target}",
                "-x",
                "c",
                "-",
                "-o",
                str(path),
                *(["-dynamiclib"] if path.suffix else []),
            ],
            input="int main(void) {return 0;}",
            text=True,
            check=True,
        )

    def test_allowed(self):
        self.compile(self.plugin, "arm64", "14.0")
        check(self.app, "14.4")

    def test_newer_plugin(self):
        self.compile(self.plugin, "arm64", "15.0")
        with self.assertRaisesRegex(ValueError, "example.dylib requires macOS 15"):
            check(self.app, "14.4")

    def test_wrong_architecture(self):
        self.compile(self.plugin, "x86_64", "14.4")
        with self.assertRaisesRegex(ValueError, "No macOS arm64"):
            check(self.app, "14.4")

    def test_external_library(self):
        self.replace_dependency("/usr/local/lib/example.dylib")
        with self.assertRaisesRegex(
            ValueError, "external library or search path /usr/local/lib/example.dylib"
        ):
            check(self.app, "14.4")

    def replace_dependency(self, name):
        self.compile(self.plugin, "arm64", "14.4")
        subprocess.run(
            ["install_name_tool", "-change", "/usr/lib/libSystem.B.dylib", name, str(self.plugin)], check=True
        )

    def test_inherited_run_path(self):
        framework = self.app / "Contents/Frameworks/libExample.dylib"
        framework.parent.mkdir()
        self.compile(framework, "arm64", "14.4")
        subprocess.run(
            ["install_name_tool", "-add_rpath", "@executable_path/../Frameworks", str(self.main)], check=True
        )
        self.replace_dependency("@rpath/libExample.dylib")
        check(self.app, "14.4")
        framework.unlink()
        with self.assertRaisesRegex(ValueError, "cannot resolve bundled library @rpath"):
            check(self.app, "14.4")

    def test_loader_path_outside_bundle(self):
        self.compile(self.app.parent / "outside.dylib", "arm64", "14.4")
        self.replace_dependency("@loader_path/../../../outside.dylib")
        with self.assertRaisesRegex(ValueError, "cannot resolve bundled library"):
            check(self.app, "14.4")

    def test_external_search_path(self):
        self.replace_dependency("@rpath/libExample.dylib")
        subprocess.run(["install_name_tool", "-add_rpath", "/opt/homebrew/lib", str(self.plugin)], check=True)
        with self.assertRaisesRegex(ValueError, "external library or search path"):
            check(self.app, "14.4")

    def test_escaping_path_before_valid_path(self):
        self.replace_dependency("@rpath/other.dylib")
        self.compile(self.plugin.parent / "other.dylib", "arm64", "14.4")
        subprocess.run(
            [
                "install_name_tool",
                "-add_rpath",
                "@loader_path/../../../lib",
                "-add_rpath",
                "@loader_path/.",
                str(self.plugin),
            ],
            check=True,
        )
        with self.assertRaisesRegex(ValueError, "search path escapes"):
            check(self.app, "14.4")
        check(self.app, "14.4", strip_sdk_rpaths=True)
        check(self.app, "14.4")
