#!/usr/bin/env python3
"""Receive explicitly paired Ace 6 log streams on a selected LAN address."""
import argparse
import contextlib
import hmac
import json
import os
from pathlib import Path
import secrets
import socket
import sqlite3
import struct
import zlib

RECORD_BYTES = 1024
HEADER = struct.Struct('<IHH16sQQQQII')
ACK = struct.Struct('<Q')
MAGIC = 0x31523641


def decode_record(data, session=None):
    if len(data) != RECORD_BYTES:
        raise ValueError('record size')
    magic, version, kind, identity, sequence, ns, start, end, length, checksum = HEADER.unpack_from(data)
    if magic != MAGIC or version != 1 or kind not in (1, 2, 3) or not sequence or length > 960:
        raise ValueError('record header')
    if session is not None and identity != session:
        raise ValueError('session changed')
    checked = data[:60] + b'\0' * 4 + data[64:]
    if zlib.crc32(checked) != checksum:
        raise ValueError('record checksum')
    if kind == 1 and (end < start or end - start != length):
        raise ValueError('log interval')
    return dict(session=identity.hex(), sequence=sequence, monotonic_ns=ns,
                kind=kind, source_start=start, source_end=end,
                payload=data[64:64 + length])


def receive_exact(connection, count):
    result = bytearray()
    while len(result) < count:
        part = connection.recv(count - len(result))
        if not part:
            raise EOFError('connection closed')
        result.extend(part)
    return bytes(result)


def open_database(path):
    database = sqlite3.connect(path)
    database.execute('PRAGMA journal_mode=WAL')
    database.execute('PRAGMA synchronous=FULL')
    database.execute('''CREATE TABLE IF NOT EXISTS records (
        session BLOB NOT NULL, sequence INTEGER NOT NULL, data BLOB NOT NULL,
        PRIMARY KEY(session, sequence))''')
    database.commit()
    return database


def receive_session(connection, token, database):
    connection.settimeout(5)
    hello = receive_exact(connection, 56)
    if hello[:8] != b'ACE6LOG1' or not hmac.compare_digest(hello[24:], token):
        raise ValueError('pairing rejected')
    session = hello[8:24]
    last = database.execute('SELECT COALESCE(MAX(sequence), 0) FROM records WHERE session=?',
                            (session,)).fetchone()[0]
    connection.sendall(ACK.pack(last))
    print(json.dumps(dict(event='connected', session=session.hex(), acknowledged=last)), flush=True)
    while True:
        data = receive_exact(connection, RECORD_BYTES)
        record = decode_record(data, session)
        sequence = record['sequence']
        if sequence > 0x7fffffffffffffff:
            raise ValueError('sequence exceeds database range')
        if sequence <= last:
            existing = database.execute('SELECT data FROM records WHERE session=? AND sequence=?',
                                         (session, sequence)).fetchone()
            if existing is None or existing[0] != data:
                raise ValueError('conflicting replay')
        else:
            with database:
                database.execute('INSERT INTO records VALUES (?, ?, ?)', (session, sequence, data))
            if sequence > last + 1:
                print(json.dumps(dict(event='journal_gap', session=session.hex(),
                                      first_missing=last + 1, next_sequence=sequence)), flush=True)
            last = sequence
        # Acknowledge only after the durable SQLite transaction completes.
        connection.sendall(ACK.pack(sequence))
        if record['kind'] in (2, 3):
            record['payload'] = record['payload'].decode('utf-8', errors='replace')
            print(json.dumps(record, ensure_ascii=False), flush=True)


def serve(address, port, token, path, ready=None, stop=None):
    with contextlib.closing(open_database(path)) as database, socket.socket() as listener:
        listener.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        listener.bind((address, port))
        listener.listen(2)
        listener.settimeout(0.25)
        if ready is not None:
            ready(listener.getsockname()[1])
        print(json.dumps(dict(event='listening', address=address, port=listener.getsockname()[1])), flush=True)
        while stop is None or not stop.is_set():
            try:
                connection, _ = listener.accept()
            except TimeoutError:
                continue
            with connection:
                try:
                    receive_session(connection, token, database)
                except (OSError, EOFError, ValueError) as error:
                    print(json.dumps(dict(event='disconnected', reason=str(error))), flush=True)


def export_database(database, output):
    output.mkdir(parents=True, exist_ok=True)
    sessions = [row[0] for row in database.execute('SELECT DISTINCT session FROM records')]
    for session in sessions:
        with (output / (session.hex() + '.jsonl')).open('w', encoding='utf-8') as events, \
                (output / (session.hex() + '.log')).open('wb') as log:
            next_sequence, cursor = 1, 0
            for sequence, data in database.execute(
                    'SELECT sequence, data FROM records WHERE session=? ORDER BY sequence', (session,)):
                record = decode_record(data, session)
                if sequence > next_sequence:
                    gap = dict(event='journal_gap', first_missing=next_sequence, next_sequence=sequence)
                    events.write(json.dumps(gap) + '\n')
                    log.write(('\n[telemetry journal gap %d..%d]\n' % (next_sequence, sequence - 1)).encode())
                next_sequence = sequence + 1
                if record['kind'] == 1:
                    if record['source_start'] > cursor:
                        gap = dict(event='loader_gap', start=cursor, end=record['source_start'])
                        events.write(json.dumps(gap) + '\n')
                        log.write(('\n[loader log gap %d..%d]\n' % (cursor, record['source_start'])).encode())
                    log.write(record['payload'])
                    cursor = record['source_end']
                record['payload'] = record['payload'].decode('utf-8', errors='replace')
                events.write(json.dumps(record, ensure_ascii=False) + '\n')


def read_token(path):
    text = path.read_text(encoding='ascii').strip()
    if len(text) != 64:
        raise ValueError('pairing token must contain 64 hexadecimal characters')
    token = bytes.fromhex(text)
    if len(token) != 32:
        raise ValueError('pairing token length')
    return token


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='command', required=True)
    pair = commands.add_parser('pair')
    pair.add_argument('token_file', type=Path)
    receive = commands.add_parser('receive')
    receive.add_argument('--bind', required=True)
    receive.add_argument('--port', type=int, default=39426)
    receive.add_argument('--token-file', type=Path, required=True)
    receive.add_argument('--database', type=Path, required=True)
    export = commands.add_parser('export')
    export.add_argument('--database', type=Path, required=True)
    export.add_argument('--output', type=Path, required=True)
    spool = commands.add_parser('import-journal')
    spool.add_argument('journal', type=Path)
    spool.add_argument('--database', type=Path, required=True)
    args = parser.parse_args()
    if args.command == 'pair':
        fd = os.open(args.token_file, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
        with os.fdopen(fd, 'w', encoding='ascii', newline='\n') as file:
            file.write(secrets.token_hex(32) + '\n')
    elif args.command == 'receive':
        serve(args.bind, args.port, read_token(args.token_file), args.database)
    else:
        with contextlib.closing(open_database(args.database)) as database:
            if args.command == 'export':
                export_database(database, args.output)
            else:
                with args.journal.open('rb') as file:
                    header = file.read(4096)
                    if len(header) != 4096 or header[:8] != b'A6SPOOL1' or \
                            struct.unpack_from('<II', header, 32) != (8192, RECORD_BYTES) or \
                            zlib.crc32(header[:-4]) != struct.unpack_from('<I', header, 4092)[0]:
                        raise ValueError('journal header')
                    records = []
                    for slot in range(8192):
                        data = file.read(RECORD_BYTES)
                        if len(data) != RECORD_BYTES:
                            raise ValueError('truncated journal')
                        try:
                            record = decode_record(data, header[8:24])
                        except ValueError:
                            continue  # Zero or interrupted ring slots remain explicit sequence gaps.
                        if (record['sequence'] - 1) % 8192 == slot:
                            records.append((record['sequence'], data))
                    with database:
                        for sequence, data in sorted(records):
                            previous = database.execute('SELECT data FROM records WHERE session=? AND sequence=?',
                                                        (header[8:24], sequence)).fetchone()
                            if previous is not None and previous[0] != data:
                                raise ValueError('conflicting journal replay')
                            database.execute('INSERT OR IGNORE INTO records VALUES (?, ?, ?)',
                                             (header[8:24], sequence, data))


if __name__ == '__main__':
    main()
