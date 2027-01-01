#!/usr/bin/env python3
"""Reject a UFCS fixture executable missing the configured linker signature."""
import argparse
from pathlib import Path
import struct


MH_MAGIC_64 = 0xFEEDFACF
CPU_TYPE_ARM64 = 0x0100000C
MH_EXECUTE = 2
LC_CODE_SIGNATURE = 0x1D
CSMAGIC_EMBEDDED_SIGNATURE = 0xFADE0CC0
CSMAGIC_CODEDIRECTORY = 0xFADE0C02
CS_ADHOC = 0x2
CS_LINKER_SIGNED = 0x20000


def check_signature(executable):
    data = executable.read_bytes()
    if len(data) < 32:
        raise ValueError('truncated Mach-O header')
    magic, cpu, _, filetype, count, commands_size = struct.unpack_from('<6I', data)
    if (magic, cpu, filetype) != (MH_MAGIC_64, CPU_TYPE_ARM64, MH_EXECUTE):
        raise ValueError('expected an ARM64 Mach-O executable')
    commands_end = 32 + commands_size
    if commands_end > len(data):
        raise ValueError('truncated Mach-O load commands')
    offset = 32
    signature = None
    for _ in range(count):
        if offset + 8 > commands_end:
            raise ValueError('truncated Mach-O load command')
        command, size = struct.unpack_from('<II', data, offset)
        if size < 8 or offset + size > commands_end:
            raise ValueError('invalid Mach-O load command length')
        if command == LC_CODE_SIGNATURE:
            if size != 16 or signature is not None:
                raise ValueError('invalid code signature load command')
            start, length = struct.unpack_from('<II', data, offset + 8)
            if start < commands_end or length < 20 or start + length > len(data):
                raise ValueError('invalid code signature range')
            signature = data[start:start + length]
        offset += size
    if signature is None:
        raise ValueError('missing code signature')

    magic, length, count = struct.unpack_from('>3I', signature)
    if magic != CSMAGIC_EMBEDDED_SIGNATURE or length > len(signature) or 12 + 8 * count > length:
        raise ValueError('invalid embedded code signature')
    for index in range(count):
        slot, start = struct.unpack_from('>2I', signature, 12 + 8 * index)
        if slot == 0:
            if start < 12 + 8 * count or start + 16 > length:
                raise ValueError('invalid primary CodeDirectory range')
            magic, size, _, flags = struct.unpack_from('>4I', signature, start)
            if magic != CSMAGIC_CODEDIRECTORY or size < 16 or start + size > length:
                raise ValueError('invalid primary CodeDirectory')
            required = CS_ADHOC | CS_LINKER_SIGNED
            if flags & required != required:
                raise ValueError(f'expected an ad hoc linker signature, got CodeDirectory flags {flags:#x}')
            return flags
    raise ValueError('missing primary CodeDirectory')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executables', type=Path, nargs='+')
    for path in parser.parse_args().executables:
        try:
            print(f'{path.name}: CodeDirectory flags {check_signature(path):#x}')
        except ValueError as error:
            parser.exit(1, f'{path.name}: {error}\n')
