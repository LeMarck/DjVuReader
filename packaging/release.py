"""Validate the output of the three builders before handing it to GitHub."""

import argparse
import hashlib
import re
import zipfile
from pathlib import Path


def release_notes(changelog, version):
    sections = re.split(r"^## ", changelog, flags=re.MULTILINE)[1:]
    matches = [s for s in sections if s.split()[0] == version]
    if len(matches) != 1 or matches[0] != sections[0]:
        raise ValueError(f"Expected a single, current changelog section for {version}")
    _, _, notes = matches[0].partition("\n")
    if not notes.strip():
        raise ValueError("Empty changelog section")
    return notes.strip()


def validate_version(text, tag):
    version = re.search(r"project\(DjVuReader\s+VERSION\s+(\d+\.\d+\.\d+)\s", text)[1]
    if tag and tag != "v" + version:
        raise ValueError(f"Tag {tag} does not match project version {version}")
    return version


def assemble(root, tag=None, pr_run=None):
    version = validate_version((root / "CMakeLists.txt").read_text(), tag)
    notes = release_notes((root / "CHANGELOG.md").read_text(encoding="utf-8"), version)
    english = release_notes((root / "CHANGELOG.en.md").read_text(encoding="utf-8"), version)
    folder = root / "release"
    prefix = f"DjVuReader-{version}"
    names = [
        f"{prefix}-macOS-arm64.dmg",
        f"{prefix}-Windows-x64-Setup.exe",
        f"{prefix}-Windows-x64.zip",
        f"{prefix}-x86_64.AppImage",
        f"djvureader_{version}-1_amd64.deb",
    ]
    screenshots = folder / f"{prefix}-screenshots.zip"
    manifest = folder / "SHA256SUMS.txt"
    expected = set(names)
    if pr_run:
        expected.update([screenshots.name, manifest.name])
    if {p.name for p in folder.iterdir()} != expected:
        raise ValueError("Unexpected or missing package in release/")
    for path in folder.iterdir():
        if path.is_symlink() or not path.is_file() or path.stat().st_size == 0:
            raise ValueError(f"Invalid artifact {path}")
    with zipfile.ZipFile(folder / names[2]) as archive:
        if "DjVu Reader/DjVuReader.exe" not in archive.namelist() or archive.testzip():
            raise ValueError("Invalid portable ZIP")
    images = sorted((root / "docs/screenshots").glob("*.png"))
    if not images:
        raise ValueError("No screenshots")
    if pr_run:
        with zipfile.ZipFile(screenshots) as z:
            if z.namelist() != [image.name for image in images] or any(
                z.read(image.name) != image.read_bytes() for image in images
            ):
                raise ValueError("Screenshots differ from the merged commit")
    else:
        with zipfile.ZipFile(screenshots, "w", zipfile.ZIP_DEFLATED) as z:
            for image in images:
                z.write(image, image.name)
    sums = "".join(
        f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n"
        for p in sorted(folder.iterdir())
        if p != manifest
    )
    if pr_run:
        if manifest.read_text(encoding="utf-8") != sums:
            raise ValueError("PR package checksums differ from the manifest")
    else:
        manifest.write_text(sums, encoding="utf-8")
    repo = "https://github.com/LeMarck/DjVuReader"
    url = f"{repo}/releases/download/v{version}"
    docs = f"{repo}/blob/v{version}"
    links = [
        f"[{label}]({url}/{name})"
        for label, name in zip(
            [
                "macOS (Apple Silicon)",
                "Windows x64 (EXE)",
                "Windows x64 (ZIP)",
                "Linux x86-64 (AppImage)",
                "Debian 13 (DEB)",
            ],
            names,
        )
    ]
    body = (
        notes
        + "\n\n## Скачать\n\n"
        + "\n".join("- " + link for link in links)
        + f"\n\n[Установка]({docs}/README.md) · [English]({docs}/README.en.md)"
        + f" · [Code signing policy]({docs}/CODE_SIGNING.md) · [Privacy]({docs}/PRIVACY.md)"
        + f"\n\n[SHA-256]({url}/SHA256SUMS.txt) · [Скриншоты]({url}/{prefix}-screenshots.zip)\n"
    )
    if pr_run:
        body += f"\n[Исходная сборка PR]({repo}/actions/runs/{int(pr_run)})\n"
    body += f"\n## What's new\n\n{english}\n"
    (root / "release-notes.md").write_text(body, encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("tag", nargs="?")
    parser.add_argument("--pr-run", type=int)
    args = parser.parse_args()
    assemble(Path.cwd(), args.tag, args.pr_run)
