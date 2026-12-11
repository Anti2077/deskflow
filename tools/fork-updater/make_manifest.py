#!/usr/bin/env python3
# SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
# SPDX-License-Identifier: MIT
"""Generate the preview feed only from both real installation packages."""
import argparse
import hashlib
import json
import re
from pathlib import Path


def make_manifest(version, directory, notes):
    if not re.fullmatch(r'(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)', version):
        raise ValueError('four-part numeric version required')
    if any(int(part) > 65535 for part in version.split('.')):
        raise ValueError('version parts must fit Windows installer metadata')
    if len(notes) > 32768:
        raise ValueError('release notes exceed 32768 characters')
    base = 'https://github.com/Anti2077/deskflow/releases/'
    tag = 'anti-v' + version
    assets = {}
    for platform, suffix in [('macos-arm64', 'macos-arm64.dmg'), ('windows-x64', 'windows-x64-setup.exe')]:
        name = f'Deskflow-Anti2077-{version}-{suffix}'
        path = directory / name
        if not path.is_file() or path.is_symlink() or not 0 < path.stat().st_size <= 1024**3:
            raise ValueError(f'missing or invalid package: {name}')
        digest = hashlib.sha256()
        with path.open('rb') as stream:
            while chunk := stream.read(1024 * 1024):
                digest.update(chunk)
        assets[platform] = dict(name=name, url=base + 'download/' + tag + '/' + name,
                                sha256=digest.hexdigest(), size=path.stat().st_size)
    return dict(schema=1, channel='preview', version=version, notes=notes,
                release_url=base + 'tag/' + tag, assets=assets)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--version', required=True)
    parser.add_argument('--directory', type=Path, required=True)
    parser.add_argument('--notes', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    manifest = make_manifest(args.version, args.directory, args.notes.read_text(encoding='utf-8'))
    args.output.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')


if __name__ == '__main__':
    main()
