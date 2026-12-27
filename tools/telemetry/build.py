#!/usr/bin/env python3
"""Build the telemetry agent and record the exact local inputs."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess


def metadata(path):
    return dict(path=str(path.resolve()), bytes=path.stat().st_size,
                sha256=hashlib.sha256(path.read_bytes()).hexdigest())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cc', default='clang')
    parser.add_argument('--sdk', type=Path)
    parser.add_argument('--linker', type=Path)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--record', type=Path, required=True)
    parser.add_argument('--sanitize', action='store_true')
    args = parser.parse_args()
    root = Path(__file__).resolve().parent
    sources = [root / name for name in ('agent.c', 'journal.c', 'battery.c')]
    headers = [root / 'telemetry.h', root.parents[1] / 'hackios-xnu-kernel/xnu26/files/bsd/sys/ace6_log.h']
    command = [args.cc, '-std=c11', '-O2', '-g', '-Wall', '-Wextra', '-Werror', '-pthread']
    if args.sdk:
        if not args.linker:
            parser.error('--sdk requires --linker')
        command += ['-target', 'arm64e-apple-ios26.2', '-isysroot', str(args.sdk),
                    '--ld-path=' + str(args.linker), '-D_DARWIN_C_SOURCE', '-Wl,-adhoc_codesign',
                    '-framework', 'CoreFoundation', '-framework', 'IOKit']
    if args.sanitize:
        command += ['-fsanitize=address,undefined', '-fno-omit-frame-pointer']
    args.output.parent.mkdir(parents=True, exist_ok=True)
    command += [str(source) for source in sources] + ['-lz', '-o', str(args.output)]
    subprocess.run(command, check=True)
    args.record.parent.mkdir(parents=True, exist_ok=True)
    args.record.write_text(json.dumps(dict(command=command, sources=[metadata(p) for p in sources + headers],
                                          output=metadata(args.output), hardware_tested=False), indent=2) + '\n')
    print(json.dumps(metadata(args.output)))


if __name__ == '__main__':
    main()
