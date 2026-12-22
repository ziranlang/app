#!/usr/bin/env python3
"""Run the node contract once as ZX, native, and the same web-target scenario."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess

HERE = Path(__file__).resolve().parent
SDK = HERE.parents[2]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--output', type=Path, required=True)
BUILD = parser.parse_args().output.resolve()
if BUILD.is_relative_to(SDK):
    parser.error('Node contract output must be outside the SDK checkout')
SOURCE = HERE / 'node.ts'
EXPECTED = 'PASS: app/node installed-envelope lifecycle, paging, pick and named errors'


def run(*command, expected=None):
    result = subprocess.run([str(word) for word in command], cwd=SDK,
                            capture_output=True, text=True, timeout=300)
    if result.returncode:
        raise RuntimeError('Node contract command failed: ' + ' '.join(map(str, command)) +
                           chr(10) + result.stdout[-6000:] + result.stderr[-6000:])
    if expected is not None and result.stdout.strip() != expected:
        raise RuntimeError('Unexpected node contract output: ' + result.stdout + result.stderr)
    print(result.stdout, end='', flush=True)


for key in ('DISPLAY', 'WAYLAND_DISPLAY', 'XAUTHORITY', 'DBUS_SESSION_BUS_ADDRESS'):
    os.environ.pop(key, None)
os.environ['HARMONY_DESKTOP_RECOVERY'] = '0'
BUILD.mkdir(parents=True, exist_ok=True)
def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def identities():
    files = [SDK / 'ziran', SDK / 'build/ziran-compile', SDK / 'build/ziran-run',
             SDK / 'build/libzx.a', SOURCE, Path(__file__).resolve()]
    files += [HERE.parent / name for name in ('node.c', 'node-core.c', 'node.ts',
                                              'node.d.ts', 'client.c', 'zx-package.json')]
    files += [SDK / 'modules/rpc' / name for name in ('reply.c', 'reply.ts')]
    return {str(path): digest(path) for path in files}

before = identities()
image = BUILD / 'node.zx'
native = BUILD / 'node-native'
run(SDK / 'ziran', 'build', SOURCE, '-o', image)
run(SDK / 'ziran', 'run', image, expected=EXPECTED)
run(SDK / 'ziran', 'build', image, '--target', 'native', '-o', native)
run(native, expected=EXPECTED)
run(SDK / 'ziran', 'build', image, '--target', 'web', '-o', BUILD / 'node/client')
(BUILD / 'node.txt').write_text(EXPECTED + chr(10))
run('node', SDK / 'tests/benchmarks/core/browser.mjs', BUILD, 'node')
if identities() != before:
    raise RuntimeError('Node contract compiler or source inputs changed during verification')
artifacts = [image, native, *sorted((BUILD / 'node').rglob('*'))]
(BUILD / 'result.json').write_text(json.dumps({
    'status': 'passed', 'execution': ['saved-vm', 'saved-native', 'saved-web'],
    'inputs': before,
    'artifacts': {str(path): digest(path)
                  for path in artifacts if path.is_file()},
}, indent=2) + chr(10))
