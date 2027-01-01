#!/usr/bin/env python3
"""Exercise the bridge with the unchanged local ufcsd and a fake device transport."""
import argparse
from pathlib import Path
import socket
import subprocess


def check(executable, android, command, marker, result=None):
    server, provider = socket.socketpair(type=socket.SOCK_SEQPACKET)
    with server, provider:
        provider_fd = provider.fileno()
        with subprocess.Popen([executable, android, 'bridge-test', str(provider_fd)],
                              pass_fds=(provider_fd,), stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, text=True) as child:
            provider.close()
            server.settimeout(25)
            try:
                server.sendall(command)
                if result is not None:
                    assert server.recv(2) == b'R'
                    server.sendall(result)
                    server.sendall(bytes(136))
                output, _ = child.communicate(timeout=25)
            except BaseException:
                child.kill()
                raise
        print(output, end='')
        assert child.returncode == (0 if result == b'A' else 1)
        assert marker in output


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('runtime', type=Path)
    parser.add_argument('android_root', type=Path)
    args = parser.parse_args()
    request = bytes([1, 0, 0, 0, 4]) + bytes(131)
    check(args.runtime, args.android_root, request, 'ACE6_UFCS_PROVIDER_DELIVERED_AND_EXITED', b'A')
    check(args.runtime, args.android_root, request, 'ACE6_UFCS_PROVIDER_CANCELLED_AND_EXITED', b'C')
    check(args.runtime, args.android_root, bytes([1, 0, 0, 0, 16]) + bytes(131), 'ACE6_UFCS_PROVIDER_COMMAND_ERROR')
