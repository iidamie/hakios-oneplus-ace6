#!/usr/bin/env python3
"""Replay the EXIT fixture with a host build of the shared QEMU interpreter."""

import argparse
from pathlib import Path
import subprocess
import tempfile
import zipfile

from install import FIXTURE_ROOT, FIXTURE_SHA256, GUEST_FILES, copy_member, require_digest


def run(command):
    result = subprocess.run(command, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True, errors='replace', timeout=190)
    print(result.stdout, end='', flush=True)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cc', default='cc')
    parser.add_argument('--core', type=Path, required=True)
    parser.add_argument('--exit-fixture', type=Path, required=True)
    args = parser.parse_args()
    require_digest(args.exit_fixture, FIXTURE_SHA256)
    core = args.core.resolve(strict=True)
    with tempfile.TemporaryDirectory(prefix='ufcs-exit-host-') as temp:
        work = Path(temp)
        runner = work / 'guest-runner'
        source = Path(__file__).with_name('guest.c').resolve()
        subprocess.run([args.cc, '-std=c17', '-O2', '-Wall', '-Wextra', '-Werror',
                        str(source), '-ldl', '-o', str(runner)], check=True)
        guest = work / 'guest'
        with zipfile.ZipFile(args.exit_fixture) as archive:
            for name in GUEST_FILES:
                copy_member(archive, f'{FIXTURE_ROOT}/Data/{name}', guest / name, 0o444)
        result = run([runner, work / 'missing.so', guest])
        if result.returncode != 1 or 'ace6-ufcs-runtime: loader error:' not in result.stdout:
            raise RuntimeError('missing-core path did not propagate the worker failure')
        result = run([runner, core, guest])
        expected = ['UFCS_GUEST_MISSING_ENDPOINT_RETRIED', 'UFCS_GUEST_EXIT_ONLY_PASS',
                    'ace6-ufcs-runtime: QEMU cleanup status=0', 'ace6-ufcs-runtime: child exit=0']
        observed = [line for line in result.stdout.splitlines() if line in expected]
        if result.returncode or observed != expected:
            raise RuntimeError(f'guest failed: status={result.returncode}, markers={observed}')


if __name__ == '__main__':
    main()
