#!/usr/bin/env python3
"""Stage the opt-in headless EXIT fixture on the Boot and auxiliary volumes."""

import argparse
import hashlib
import plistlib
import re
import shutil
import subprocess
import tempfile
import zipfile
from pathlib import Path, PurePosixPath


LABEL = 'org.hakios.ace6.ufcs-runtime'
JOB_PATH = f'/System/Library/LaunchDaemons/{LABEL}.plist'
RELATIVE = Path('share/ace6-ufcs-runtime')
ON_DEVICE = PurePosixPath('/private/ramboot') / RELATIVE.as_posix()
CORE = 'qemu-aarch64-softmmu.framework/qemu-aarch64-softmmu'
UTM_SE_SHA256 = 'cb640d26b6edf710ef2469c05d88b3a19225ff3a3169fa7a966bd2031fe10330'
FIXTURE_ROOT = 'UFCS Runtime Check.utm'
FIXTURE_SHA256 = '722e7709d1efbe885f6167d7026fa10184d365d554becd99a967ccc6ac713799'
GUEST_FILES = ('vmlinuz-virt', 'initramfs.cpio.gz')
FRAMEWORK_PATH = re.compile(r'([A-Za-z0-9_.+-]+)\.framework/\1')
ENTRY_POINTS = {'_qemu_init', '_qemu_main_loop', '_qemu_cleanup', '_bql_unlock', '_replay_mutex_unlock'}


def sha256(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def require_digest(path, expected):
    if sha256(path) != expected:
        raise ValueError(f'unexpected SHA-256 for {path.name}')


def copy_member(archive, source, target, mode):
    target.parent.mkdir(parents=True, exist_ok=True)
    with archive.open(source) as incoming, target.open('xb') as outgoing:
        shutil.copyfileobj(incoming, outgoing)
    target.chmod(mode)


def dependencies(objdump, path):
    command = [objdump, '--macho', '--dylibs-used', str(path)]
    lines = subprocess.check_output(command, text=True).splitlines()[1:]
    return [line.strip().split(' (compatibility version ', 1)[0] for line in lines]


def stage_frameworks(output, ipa, objdump):
    require_digest(ipa, UTM_SE_SHA256)
    pending = [CORE]
    staged = {}
    with zipfile.ZipFile(ipa) as archive:
        binary_prefix = 'Payload/UTM SE.app/Frameworks/'
        while pending:
            name = pending.pop()
            if name in staged:
                continue
            if not FRAMEWORK_PATH.fullmatch(name):
                raise ValueError(f'unsupported framework path {name}')
            path = output / name
            copy_member(archive, binary_prefix + name, path, 0o555)
            imports = dependencies(objdump, path)
            for dependency in imports:
                if dependency.startswith('@rpath/'):
                    pending.append(dependency.removeprefix('@rpath/'))
                elif not dependency.startswith(('/System/Library/', '/usr/lib/')):
                    raise ValueError(f'unresolved library path {dependency}')
            staged[name] = {'bytes': path.stat().st_size, 'sha256': sha256(path), 'loads': imports}

    exports = subprocess.check_output(
        [objdump, '--macho', '--exports-trie', str(output / CORE)], text=True)
    symbols = {line.split()[1] for line in exports.splitlines() if line.startswith('0x')}
    if not ENTRY_POINTS <= symbols:
        raise ValueError(f'QEMU is missing {sorted(ENTRY_POINTS - symbols)}')
    return staged


def install(tree, boot, program, ipa, fixture, objdump):
    require_digest(fixture, FIXTURE_SHA256)
    launchd_path = tree / 'xpc/launchd.plist'
    configuration = plistlib.loads(launchd_path.read_bytes())
    destination = boot / RELATIVE
    if destination.exists() or JOB_PATH in configuration['LaunchDaemons']:
        raise FileExistsError('the headless guest has already been staged')

    job = {
        'Label': LABEL,
        'ProgramArguments': [str(ON_DEVICE / 'guest-runner'), str(ON_DEVICE / 'Frameworks' / CORE),
                             str(ON_DEVICE / 'guest')],
        'RunAtLoad': True,
        'UserName': 'mobile',
        'ProcessType': 'Background',
        'StandardInPath': '/dev/null',
        'StandardOutPath': '/dev/console',
        'StandardErrorPath': '/dev/console',
    }
    with tempfile.TemporaryDirectory(prefix='ufcs-stage-', dir=boot) as temp:
        staged = Path(temp) / 'runtime'
        with zipfile.ZipFile(fixture) as archive:
            for name in GUEST_FILES:
                copy_member(archive, f'{FIXTURE_ROOT}/Data/{name}', staged / 'guest' / name, 0o444)
        frameworks = stage_frameworks(staged / 'Frameworks', ipa, objdump)
        shutil.copyfile(program, staged / 'guest-runner')
        (staged / 'guest-runner').chmod(0o555)
        configuration['LaunchDaemons'][JOB_PATH] = job
        destination.parent.mkdir(parents=True, exist_ok=True)
        staged.rename(destination)
    with tempfile.NamedTemporaryFile(dir=launchd_path.parent, delete=False) as pending:
        pending.write(plistlib.dumps(configuration, fmt=plistlib.FMT_BINARY))
    pending_plist = Path(pending.name)
    pending_plist.chmod(launchd_path.stat().st_mode & 0o777)
    pending_plist.replace(launchd_path)
    return {'job': job, 'frameworks': frameworks}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--aux-tree', type=Path, required=True)
    parser.add_argument('--boot-tree', type=Path, required=True)
    parser.add_argument('--program', type=Path, required=True)
    parser.add_argument('--utm-se', type=Path, required=True)
    parser.add_argument('--exit-fixture', type=Path, required=True)
    parser.add_argument('--objdump', default='llvm-objdump')
    args = parser.parse_args()
    result = install(args.aux_tree, args.boot_tree, args.program, args.utm_se, args.exit_fixture, args.objdump)
    print(f"{LABEL}: staged {len(result['frameworks'])} ARM64 frameworks")


if __name__ == '__main__':
    main()
