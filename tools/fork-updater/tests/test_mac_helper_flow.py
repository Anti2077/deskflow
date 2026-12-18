#!/usr/bin/env python3
# SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
# SPDX-License-Identifier: MIT
"""Portable orchestration checks. Native signing, mounting and TCC are stubbed.

Exercises the production shell's real hash, validation order, file replacement,
reset scope, receipt, failure and rollback paths without touching real privacy grants.
Run mac_helper_test.py on macOS as well for real package/signature checks.
"""
import hashlib
import os
from pathlib import Path
import plistlib
import subprocess
import sys
import tempfile
import unittest

STUB = '''import hashlib, os, pathlib, plistlib, shutil, sys
name, *args = sys.argv[1:]
root = pathlib.Path(os.environ['FIXTURE_ROOT'])
def version(path):
    return plistlib.loads((path/'Contents/Info.plist').read_bytes())['CFBundleVersion']
if name == 'plist':
    data = plistlib.loads(pathlib.Path(args[-1]).read_bytes())
    print(data[args[1].split(':')[-1]])
elif name == 'hash':
    p = pathlib.Path(args[-1]); print(hashlib.sha256(p.read_bytes()).hexdigest(), str(p))
elif name == 'mount':
    if args[0] == 'attach':
        shutil.copytree(root/'volume', args[args.index('-mountpoint')+1], dirs_exist_ok=True)
elif name == 'copy':
    shutil.copytree(args[0], args[1])
elif name == 'sign':
    if os.environ.get('FAIL_SIGNATURE') == '1': sys.exit(1)
elif name == 'arch':
    if os.environ.get('FAIL_ARCH') == '1': sys.exit(1)
elif name == 'live':
    if os.environ.get('LIVE_CORE') == '1': print('123'); sys.exit(0)
    sys.exit(1)
elif name == 'reset':
    assert args == ['reset', 'Accessibility', 'org.deskflow.deskflow'], args
    assert version(root/'Deskflow.app') == '1.27.0.36', 'reset before replacement'
    with (root/'calls').open('a') as f: f.write('reset\\n')
    if os.environ.get('FAIL_RESET') == '1': sys.exit(1)
elif name == 'open':
    v = version(pathlib.Path(args[-1]))
    with (root/'calls').open('a') as f: f.write('open:'+v+'\\n')
    if v == '1.27.0.36' and os.environ.get('FAIL_OPEN') == '1': sys.exit(1)
'''


class MacHelperFlowTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory(prefix='deskflow helper flow ')
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.target = self.root/'Deskflow.app'
        self.app(self.target, '1.27.0.35')
        self.app(self.root/'volume/Deskflow.app', '1.27.0.36')
        self.package = self.root/'verified package.dmg'
        self.package.write_bytes(b'fixture-package')
        self.digest = hashlib.sha256(self.package.read_bytes()).hexdigest()
        stub = self.root/'stub.py'
        stub.write_text(STUB)
        helper = (Path(__file__).resolve().parents[1]/'deskflow-updater').read_text()
        for command, name in {
            '/usr/libexec/PlistBuddy': 'plist', '/usr/bin/shasum': 'hash',
            '/usr/bin/hdiutil': 'mount', '/usr/bin/ditto': 'copy',
            '/usr/bin/codesign': 'sign', '/usr/bin/lipo': 'arch',
            '/usr/sbin/lsof': 'live', '/usr/bin/tccutil': 'reset',
            '/usr/bin/open': 'open',
        }.items():
            helper = helper.replace(command, f'"{sys.executable}" "{stub}" {name}')
        # Exercise bounded live-process refusal without waiting 30 real seconds.
        helper = helper.replace('/bin/sleep 1', '/bin/true')
        self.helper = self.root/'helper.sh'
        self.helper.write_text(helper)

    def app(self, path, version):
        (path/'Contents/MacOS').mkdir(parents=True)
        (path/'Contents/Info.plist').write_bytes(plistlib.dumps({
            'CFBundleIdentifier': 'org.deskflow.deskflow', 'CFBundleVersion': version,
        }))

    def invoke(self, expected, installed='1.27.0.35', calls=(), digest=None, pid='2147483647', **extra):
        env = dict(os.environ, HOME=str(self.root/'home'), FIXTURE_ROOT=str(self.root), **extra)
        result = subprocess.run([
            '/bin/sh', str(self.helper), '--package', str(self.package),
            '--sha256', digest or self.digest, '--version', '1.27.0.36',
            '--pid', pid, '--target', str(self.target),
        ], env=env, capture_output=True, timeout=10)
        self.assertEqual(result.returncode == 0, expected, result.stdout + result.stderr)
        version = plistlib.loads((self.target/'Contents/Info.plist').read_bytes())['CFBundleVersion']
        self.assertEqual(version, installed)
        callfile = self.root/'calls'
        self.assertEqual(callfile.read_text().splitlines() if callfile.exists() else [], list(calls))
        return self.root/'home/Library/Logs/Deskflow/accessibility-reset-version'

    def test_success_resets_once_after_replacement(self):
        receipt = self.invoke(True, '1.27.0.36', ['reset', 'open:1.27.0.36'])
        self.assertEqual(receipt.read_text(), '1.27.0.36\n'+str(self.target)+'\n')

    def test_bad_digest_never_resets(self):
        self.invoke(False, calls=['open:1.27.0.35'], digest='0'*64)

    def test_bad_bundle_version_never_resets(self):
        info = self.root/'volume/Deskflow.app/Contents/Info.plist'
        data = plistlib.loads(info.read_bytes()); data['CFBundleVersion'] = '1.27.0.99'
        info.write_bytes(plistlib.dumps(data))
        self.invoke(False, calls=['open:1.27.0.35'])

    def test_bad_signature_never_resets(self):
        self.invoke(False, calls=['open:1.27.0.35'], FAIL_SIGNATURE='1')

    def test_wrong_arch_never_resets(self):
        self.invoke(False, calls=['open:1.27.0.35'], FAIL_ARCH='1')

    def test_live_gui_never_resets(self):
        self.invoke(False, pid=str(os.getpid()))

    def test_live_core_never_resets(self):
        self.invoke(False, calls=['open:1.27.0.35'], LIVE_CORE='1')

    def test_reset_failure_still_opens_recovery_ui(self):
        receipt = self.invoke(True, '1.27.0.36', ['reset', 'open:1.27.0.36'], FAIL_RESET='1')
        self.assertFalse(receipt.exists())

    def test_launch_failure_restores_old_app(self):
        self.invoke(False, calls=['reset', 'open:1.27.0.36', 'open:1.27.0.35'], FAIL_OPEN='1')


if __name__ == '__main__':
    unittest.main(verbosity=2)
