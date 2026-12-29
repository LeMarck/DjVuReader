"""Run the same source checks locally and in the Code quality workflow."""

import argparse
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUILD = "build-quality"


def run(*args, **kwargs):
    return subprocess.run(args, check=True, **kwargs)


def tracked(*patterns):
    names = subprocess.check_output(["git", "ls-files", "-z", "--", *patterns])
    return [os.fsdecode(name) for name in names.split(b"\0") if name]


def formatting(write):
    cpp = tracked("*.cpp", "*.h")
    python = tracked("*.py")
    if write:
        run("clang-format", "-i", *cpp)
        run("ruff", "check", "--fix", "--select", "I", *python)
        run("ruff", "format", *python)
    else:
        run("clang-format", "--dry-run", "--Werror", *cpp)
        run("ruff", "format", "--check", *python)
    # qmlformat has no check mode. Compare its output without touching the checkout.
    changed = []
    for name in tracked("*.qml"):
        formatted = subprocess.check_output(["qmlformat", "--ignore-settings", "-l", "unix", name])
        if formatted != Path(name).read_bytes():
            if write:
                Path(name).write_bytes(formatted)
            else:
                changed.append(name)
    if changed:
        sys.exit("Run python3 tools/quality.py --format for: " + ", ".join(changed))


def analyze_cpp():
    run(
        "cmake",
        "-S",
        ".",
        "-B",
        BUILD,
        "-G",
        "Ninja",
        "-DCMAKE_BUILD_TYPE=Release",
        "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON",
        "-DREADER_SYSTEM_QML=ON",
        "-DBUILD_TESTING=ON",
    )
    # Generate Qt headers and the .moc files included by the test sources.
    targets = ("reader", "DjVuReader", "reader_tests", "update_tests", "ui_tests")
    run("cmake", "--build", BUILD, "--parallel", "3", "--target", *(t + "_autogen" for t in targets))
    extra = []
    if sys.platform == "darwin":
        sdk = subprocess.check_output(["xcrun", "--show-sdk-path"], text=True).strip()
        extra = ["--extra-arg=-isysroot", "--extra-arg=" + sdk]
    run("clang-tidy", "--quiet", "-p", BUILD, *extra, *tracked("src/*.cpp", "tests/*.cpp"))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--format", action="store_true", help="Rewrite C++, QML and Python formatting only")
    args = parser.parse_args()
    os.chdir(ROOT)
    formatting(args.format)
    if args.format:
        return
    run("ruff", "check", *tracked("*.py"))
    run("shellcheck", "-x", *tracked("*.sh"))
    run("actionlint")
    plugins = subprocess.check_output(["qmllint", "--list-plugins"], stderr=subprocess.STDOUT, text=True)
    if not any(line.split()[:1] == ["Quick"] for line in plugins.splitlines()):
        sys.exit("Install the Quick plugin for qmllint (Debian: qt6-qmllint-plugins).")
    # The window id is provided by the surrounding QML context.
    lint = subprocess.run(
        ["qmllint", "--unqualified", "info", "-W", "0", *tracked("*.qml")],
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
    )
    if lint.returncode:
        sys.stderr.buffer.write(lint.stdout)
        sys.exit("qmllint failed")
    analyze_cpp()


if __name__ == "__main__":
    main()
