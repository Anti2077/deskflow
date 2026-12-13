#!/usr/bin/env python3
# SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
# SPDX-License-Identifier: MIT
import hashlib
import importlib.util
from pathlib import Path
import tempfile
import unittest

spec = importlib.util.spec_from_file_location('make_manifest', Path(__file__).resolve().parents[1] / 'make_manifest.py')
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


class ManifestTests(unittest.TestCase):
    def test_hashes_both_real_files(self):
        with tempfile.TemporaryDirectory() as folder:
            directory = Path(folder)
            for suffix in ['macos-arm64.dmg', 'windows-x64-setup.exe']:
                (directory / ('Deskflow-Anti2077-1.27.0.36-' + suffix)).write_bytes(b'package fixture')
            feed = module.make_manifest('1.27.0.36', directory, 'notes')
            self.assertEqual(len(feed['assets']), 2)
            for asset in feed['assets'].values():
                self.assertEqual(asset['sha256'], hashlib.sha256(b'package fixture').hexdigest())
                self.assertEqual(asset['size'], 15)

    def test_missing_platform_cannot_make_feed(self):
        with tempfile.TemporaryDirectory() as folder:
            with self.assertRaises(ValueError):
                module.make_manifest('1.27.0.36', Path(folder), '')

    def test_reject_invalid_versions(self):
        for version in ['1.27.0', '1.27.0.36-beta', '1.27.0.65536', '1.27.0.036']:
            with self.subTest(version=version), self.assertRaises(ValueError):
                module.make_manifest(version, Path('/unused'), '')


if __name__ == '__main__':
    unittest.main()
