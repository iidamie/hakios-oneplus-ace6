#!/usr/bin/env python3
"""Exercise the real portable sender, durable receiver and offline journal."""
import contextlib
import importlib.util
import json
import plistlib
from pathlib import Path
import socket
import sqlite3
import struct
import subprocess
import sys
import tempfile
import threading
import time
import unittest
import zlib

spec = importlib.util.spec_from_file_location('receiver', Path(__file__).with_name('receiver.py'))
receiver = importlib.util.module_from_spec(spec)
spec.loader.exec_module(receiver)
install_spec = importlib.util.spec_from_file_location('install', Path(__file__).with_name('install.py'))
installer = importlib.util.module_from_spec(install_spec)
install_spec.loader.exec_module(installer)
AGENT = Path(sys.argv.pop(1)).resolve()


def wait_for(predicate, timeout=15):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if predicate():
            return
        time.sleep(0.05)
    raise AssertionError('condition timed out')


class TelemetryTest(unittest.TestCase):
    def test_auxiliary_install_is_explicit_and_idempotent(self):
        with tempfile.TemporaryDirectory() as temporary:
            tree = Path(temporary)
            (tree / 'xpc').mkdir()
            launchd = tree / 'xpc/launchd.plist'
            original_job = {'Label': 'existing', 'ProgramArguments': ['/existing']}
            launchd.write_bytes(plistlib.dumps({'LaunchDaemons': {'existing': original_job}, 'Other': 42}))
            token = tree / 'token'
            token.write_text('aa' * 32 + '\n')
            for _ in range(2):
                installer.install(tree, AGENT, '192.168.1.2', 39426, token, '/private/var/tmp/ace6.spool')
            actual = plistlib.loads(launchd.read_bytes())
            self.assertEqual(actual['Other'], 42)
            self.assertEqual(actual['LaunchDaemons']['existing'], original_job)
            self.assertEqual(len(actual['LaunchDaemons']), 2)
            self.assertEqual(actual['LaunchDaemons'][installer.JOB_PATH]['UserName'], 'root')
            self.assertEqual((tree / 'etc/ace6-telemetry.token').stat().st_mode & 0o777, 0o600)
            with self.assertRaises(ValueError):
                installer.install(tree, AGENT, '192.168.1.2', 39426, token, '/etc/spool')

    def test_transfer_reconnect_restart_import_and_pairing(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            token_file = root / 'token'
            token_file.write_text('1a' * 32 + '\n')
            token = receiver.read_token(token_file)
            database_path = root / 'records.sqlite'
            database = receiver.open_database(database_path)
            database.close()
            incoming = root / 'input.log'
            first = b'cold boot\n' + bytes(range(256)) * 19
            incoming.write_bytes(first)
            journal = root / 'spool'
            # Start capture while the receiver is absent.
            with socket.socket() as reservation:
                reservation.bind(('127.0.0.1', 0))
                port = reservation.getsockname()[1]
            command = [str(AGENT), '127.0.0.1', str(port), str(token_file), str(journal), '--input', str(incoming)]
            process = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            threads = []
            try:
                wait_for(lambda: journal.exists() and journal.stat().st_size == 8392704)
                time.sleep(0.4)
                stop = threading.Event()
                ready = threading.Event()
                thread = threading.Thread(target=receiver.serve,
                    args=('127.0.0.1', port, token, database_path, lambda _: ready.set(), stop))
                thread.start()
                threads.append((thread, stop))
                self.assertTrue(ready.wait(5))

                def log_bytes():
                    with contextlib.closing(receiver.open_database(database_path)) as database:
                        rows = database.execute('SELECT data FROM records ORDER BY sequence').fetchall()
                    return b''.join(receiver.decode_record(row[0])['payload'] for row in rows)

                wait_for(lambda: log_bytes() == first)
                # Reject an unrelated sender before any DB writes.
                with socket.create_connection(('127.0.0.1', port), timeout=3) as invalid:
                    invalid.sendall(b'ACE6LOG1' + b'x' * 16 + b'0' * 32)
                    # The single receiver is busy with the real stream. Disconnect
                    # below to let it process the queued invalid handshake.
                process.terminate()
                _, stderr = process.communicate(timeout=5)
                self.assertEqual(process.returncode, 0, stderr.decode())
                time.sleep(0.3)
                # A process restart recovers source cursor and resends safely.
                second = b'replug and charge\n' * 113
                with incoming.open('ab') as file:
                    file.write(second)
                process = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
                wait_for(lambda: log_bytes() == first + second)
                # Break the receiving socket and listener, keep collecting locally.
                stop.set()
                thread.join(timeout=6)  # idle socket timeout
                self.assertFalse(thread.is_alive())
                third = b'network absent\n' * 87
                with incoming.open('ab') as file:
                    file.write(third)
                time.sleep(0.4)
                next_stop, next_ready = threading.Event(), threading.Event()
                thread = threading.Thread(target=receiver.serve,
                    args=('127.0.0.1', port, token, database_path, lambda _: next_ready.set(), next_stop))
                thread.start()
                threads.append((thread, next_stop))
                self.assertTrue(next_ready.wait(5))
                wait_for(lambda: log_bytes() == first + second + third)
                process.terminate()
                _, stderr = process.communicate(timeout=5)
                self.assertEqual(process.returncode, 0, stderr.decode())
                export = root / 'export'
                with contextlib.closing(receiver.open_database(database_path)) as database:
                    receiver.export_database(database, export)
                self.assertEqual(next(export.glob('*.log')).read_bytes(), first + second + third)
                imported = root / 'import.sqlite'
                subprocess.run([sys.executable, str(Path(receiver.__file__)), 'import-journal', str(journal),
                                '--database', str(imported)], check=True)
                with sqlite3.connect(imported) as db:
                    imported_rows = db.execute('SELECT data FROM records ORDER BY sequence').fetchall()
                self.assertEqual(b''.join(receiver.decode_record(row[0])['payload'] for row in imported_rows),
                                 first + second + third)
            finally:
                if process.poll() is None:
                    process.terminate()
                    process.communicate(timeout=5)
                for thread, stop in threads:
                    stop.set()
                    thread.join(timeout=6)

    def test_crc_and_gap_export(self):
        session = bytes(range(16))
        def packet(sequence, start, payload):
            data = bytearray(receiver.HEADER.pack(receiver.MAGIC, 1, 1, session, sequence, 123,
                start, start + len(payload), len(payload), 0) + payload.ljust(960, b'\0'))
            struct.pack_into('<I', data, 60, zlib.crc32(data))
            return bytes(data)
        valid = packet(3, 10, b'abc\n')
        self.assertEqual(receiver.decode_record(valid)['payload'], b'abc\n')
        corrupt = bytearray(valid)
        corrupt[100] ^= 1
        with self.assertRaises(ValueError):
            receiver.decode_record(corrupt)
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            with contextlib.closing(receiver.open_database(root / 'db')) as db:
                with db:
                    db.execute('INSERT INTO records VALUES (?, ?, ?)', (session, 3, valid))
                receiver.export_database(db, root / 'out')
            events = [json.loads(line) for line in next((root / 'out').glob('*.jsonl')).read_text().splitlines()]
            self.assertEqual([event.get('event') for event in events[:2]], ['journal_gap', 'loader_gap'])

    def test_receiver_durable_ack_duplicate_and_bad_token(self):
        session, token = b's' * 16, b't' * 32
        data = bytearray(receiver.HEADER.pack(receiver.MAGIC, 1, 1, session, 1, 456, 0, 1, 1, 0) +
                         b'x' + b'\0' * 959)
        struct.pack_into('<I', data, 60, zlib.crc32(data))
        failures = []
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / 'db'
            def handle(connection):
                with connection, contextlib.closing(receiver.open_database(path)) as database:
                    try:
                        receiver.receive_session(connection, token, database)
                    except (EOFError, ValueError) as error:
                        failures.append(str(error))
            for attempt in range(3):
                client, server = socket.socketpair()
                thread = threading.Thread(target=handle, args=(server,))
                thread.start()
                with client:
                    client.sendall(b'ACE6LOG1' + session + (b'?' * 32 if attempt == 2 else token))
                    if attempt == 2:
                        self.assertEqual(client.recv(8), b'')
                    else:
                        acknowledged = receiver.ACK.unpack(receiver.receive_exact(client, 8))[0]
                        self.assertEqual(acknowledged, attempt)
                        client.sendall(data)
                        self.assertEqual(receiver.ACK.unpack(receiver.receive_exact(client, 8))[0], 1)
                        with sqlite3.connect(path) as db:
                            self.assertEqual(db.execute('SELECT COUNT(*) FROM records').fetchone()[0], 1)
                thread.join(5)
                self.assertFalse(thread.is_alive())
            self.assertIn('pairing rejected', failures)


unittest.main()
