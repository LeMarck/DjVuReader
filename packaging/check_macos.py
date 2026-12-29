"""Check the arm64 deployment target of every Mach-O in an app bundle."""

import plistlib
import re
import subprocess
import sys
from pathlib import Path


def version(value):
    parts = tuple(map(int, value.split(".")))
    return parts + (0,) * (3 - len(parts))


def expand_path(name, loader, main):
    prefix, _, suffix = name.partition("/")
    base = {"@loader_path": loader.parent, "@executable_path": main.parent}.get(prefix)
    if base is None:
        raise ValueError(f"{loader} references external library or search path {name}")
    return (base / suffix).resolve()


def run_paths(output):
    return re.findall(r"cmd LC_RPATH\s+cmdsize \d+\s+path (.*?) \(offset \d+\)", output)


def check_dependencies(main, binaries):
    # A plugin may inherit the executable's run paths. Never use host libraries
    # to satisfy a bundled dependency, even if they exist on the build machine.
    paths = {}
    for loader, output in binaries.items():
        paths[loader] = []
        for entry in run_paths(output):
            directory = expand_path(entry, loader, main)
            if not directory.is_relative_to(main.parents[2]):
                raise ValueError(f"{loader} search path escapes the bundle: {entry}")
            paths[loader].append(directory)
    for loader, output in binaries.items():
        names = re.findall(
            r"cmd LC_(?:LOAD|LOAD_WEAK|REEXPORT|LOAD_UPWARD)_DYLIB\s+cmdsize \d+\s+name (.*?) \(offset \d+\)",
            output,
        )
        for name in names:
            if name.startswith(("/System/Library/", "/usr/lib/")):
                continue
            if name.startswith("@rpath/"):
                candidates = [(base / name[7:]).resolve() for base in paths[loader] + paths[main]]
            else:
                candidates = [expand_path(name, loader, main)]
            if not any(path in binaries for path in candidates):
                raise ValueError(f"{loader} cannot resolve bundled library {name}")


def check(app, target, strip_sdk_rpaths=False):
    with (app / "Contents/Info.plist").open("rb") as stream:
        info = plistlib.load(stream)
    if info.get("LSMinimumSystemVersion") != target:
        raise ValueError(f"Expected LSMinimumSystemVersion {target}")
    main = app / "Contents/MacOS" / info["CFBundleExecutable"]
    checked = {}
    for path in app.rglob("*"):
        if path.is_symlink() or not path.is_file():
            continue
        with path.open("rb") as stream:
            # Thin and universal Mach-O magic numbers, in either byte order.
            magic = stream.read(4)
        if not any(
            int.from_bytes(magic, order) in (0xFEEDFACE, 0xFEEDFACF, 0xCAFEBABE, 0xCAFEBABF)
            for order in ("little", "big")
        ):
            continue
        command = ["otool", "-arch", "arm64", "-l", str(path)]
        output = subprocess.check_output(command, text=True)
        if strip_sdk_rpaths:
            # Qt plugins moved from the SDK can retain obsolete relative search paths.
            for entry in run_paths(output):
                if entry.startswith("@loader_path/") and not expand_path(entry, path, main).is_relative_to(
                    app.resolve()
                ):
                    subprocess.run(["install_name_tool", "-delete_rpath", entry, str(path)], check=True)
                    output = subprocess.check_output(command, text=True)
        match = re.search(
            r"cmd LC_BUILD_VERSION\s+cmdsize \d+\s+platform (?:1|MACOS)\s+minos ([\d.]+)", output
        )
        if not match:
            raise ValueError(f"No macOS arm64 deployment target in {path}")
        minimum = match[1]
        if version(minimum) > version(target):
            raise ValueError(f"{path} requires macOS {minimum}, expected at most {target}")
        checked[path.resolve()] = output
    if main.resolve() not in checked:
        raise ValueError(f"Missing Mach-O executable {main}")
    check_dependencies(main.resolve(), checked)
    print(f"Checked {len(checked)} arm64 binaries for macOS {target}")


if __name__ == "__main__":
    check(Path(sys.argv[1]), sys.argv[2], strip_sdk_rpaths=sys.argv[3:] == ["--strip-sdk-rpaths"])
