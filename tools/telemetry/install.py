#!/usr/bin/env python3
"""Install an explicitly configured agent into an extracted auxiliary APFS tree."""
import argparse
import ipaddress
from pathlib import Path
import plistlib
import shutil

LABEL = 'com.hakios.ace6.telemetry'
JOB_PATH = '/System/Library/LaunchDaemons/' + LABEL + '.plist'


def install(tree, agent, address, port, token, journal):
    address = str(ipaddress.IPv4Address(address))
    if not 1 <= port <= 65535:
        raise ValueError('invalid port')
    if not journal.startswith('/private/var/tmp/') or '..' in Path(journal).parts:
        raise ValueError('journal must be an absolute path below /private/var/tmp')
    # Keep private pairing material in this local auxiliary tree.
    text = token.read_text(encoding='ascii').strip()
    if len(text) != 64 or len(bytes.fromhex(text)) != 32:
        raise ValueError('invalid token')
    launchd_path = tree / 'xpc/launchd.plist'
    configuration = plistlib.loads(launchd_path.read_bytes())
    job = dict(Label=LABEL, ProgramArguments=[
        '/hakios/sbin/ace6-telemetry', address, str(port), '/hakios/etc/ace6-telemetry.token', journal],
        RunAtLoad=True, KeepAlive=True, ThrottleInterval=10, UserName='root',
        StandardOutPath='/dev/console', StandardErrorPath='/dev/console')
    (tree / 'sbin').mkdir(exist_ok=True)
    (tree / 'etc').mkdir(exist_ok=True)
    shutil.copy2(agent, tree / 'sbin/ace6-telemetry')
    (tree / 'sbin/ace6-telemetry').chmod(0o755)
    (tree / 'etc/ace6-telemetry.token').write_text(text.lower() + '\n', encoding='ascii')
    (tree / 'etc/ace6-telemetry.token').chmod(0o600)
    configuration['LaunchDaemons'][JOB_PATH] = job
    launchd_path.write_bytes(plistlib.dumps(configuration, fmt=plistlib.FMT_BINARY))
    return job


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--aux-tree', type=Path, required=True)
    parser.add_argument('--agent', type=Path, required=True)
    parser.add_argument('--receiver', required=True)
    parser.add_argument('--port', type=int, default=39426)
    parser.add_argument('--token-file', type=Path, required=True)
    parser.add_argument('--journal', default='/private/var/tmp/ace6-telemetry.spool')
    args = parser.parse_args()
    install(args.aux_tree, args.agent, args.receiver, args.port, args.token_file, args.journal)


if __name__ == '__main__':
    main()
