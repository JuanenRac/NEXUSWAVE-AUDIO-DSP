"""NEXUSWAVE-AUDIO-DSP - the inputs of the RDS over real connections on this computer: the program rds_live takes UECP and
"now playing" over TCP and from a file, and the groups it would send are read back with the Python analyser.

Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
"""
import queue
import socket
import subprocess
import tempfile
import threading
import time
import unittest
from pathlib import Path

from test_measurements import ROOT, analyzer

PROGRAM = ROOT / "build" / "tests" / "rds_live"
STATION = "nexuswave-rds=1\npi=E2C1\nps=NEXUS FM\nradiotext=Radio de Yecla\npty=10\n"


def crc(data: bytes) -> int:
    """CRC of UECP: CCITT from FFFF, sent inverted. Written here apart from the C++ one on purpose."""
    value = 0xFFFF
    for byte in data:
        value ^= byte << 8
        for _ in range(8):
            value = (value << 1 ^ 0x1021 if value & 0x8000 else value << 1) & 0xFFFF
    return value ^ 0xFFFF


def frame(message: bytes) -> bytes:
    body = bytes([0, 0, 0, len(message)]) + message
    body += crc(body).to_bytes(2, "big")
    out = bytearray([0xFE])
    for byte in body:
        out += bytes([0xFD, byte - 0xFD]) if byte >= 0xFD else bytes([byte])
    out.append(0xFF)
    return bytes(out)


def free_port() -> int:
    with socket.socket() as probe:
        probe.bind(("127.0.0.1", 0))
        return probe.getsockname()[1]


@unittest.skipUnless(PROGRAM.is_file(), "rds_live is built on Linux only")
class RdsLiveTest(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.addCleanup(self.folder.cleanup)
        self.settings = Path(self.folder.name) / "station.rds"
        self.item = Path(self.folder.name) / "playing.txt"

    def start(self, extra: str, *options: str):
        self.settings.write_text(STATION + extra, encoding="utf-8")
        process = subprocess.Popen([str(PROGRAM), str(self.settings), "--rate", "500", *options], stdout=subprocess.PIPE,
                                   text=True)
        self.groups = queue.Queue()
        reader = threading.Thread(target=lambda: [self.groups.put(line) for line in process.stdout], daemon=True)
        reader.start()

        def stop():
            process.kill()
            process.wait()
            reader.join(5)
            process.stdout.close()

        self.addCleanup(stop)

    def wait_for(self, wanted, seconds: float = 20.0):
        """Reads groups until what a receiver has decoded from the last ones satisfies wanted."""
        groups = []
        end = time.monotonic() + seconds
        while time.monotonic() < end:
            try:
                groups.append([int(word, 16) for word in self.groups.get(timeout=1).split()])
            except queue.Empty:
                continue
            groups = groups[-200:]
            if len(groups) == 200:
                if wanted(analyzer.rds_programme(groups), groups):
                    return groups
                groups = groups[-100:]
        self.fail("the groups expected did not arrive")

    def connect(self, port: int) -> socket.socket:
        end = time.monotonic() + 10
        while True:
            try:
                connection = socket.create_connection(("127.0.0.1", port), timeout=5)
                self.addCleanup(connection.close)
                return connection
            except OSError:
                if time.monotonic() > end:
                    raise
                time.sleep(0.05)

    def test_uecp_over_tcp_reaches_the_receiver(self):
        port = free_port()
        self.start(f"uecp=1\nuecp_port={port}\n")
        self.wait_for(lambda programme, _: programme["ps"] == "NEXUS FM")
        source = self.connect(port)
        data = frame(bytes([0x02, 0, 0]) + b"DIRECTO " + bytes([0x0A, 0, 0, 5, 0]) + b"Gol!")
        source.sendall(data[:7])  # a frame may arrive in pieces
        time.sleep(0.1)
        source.sendall(data[7:])
        self.wait_for(lambda programme, _: programme["ps"] == "DIRECTO " and programme["radiotext"] == "Gol!")

    def test_now_playing_over_tcp_and_from_a_file(self):
        port = free_port()
        self.start(f"now_playing=1\nnow_playing_port={port}\nnow_playing_rtplus=1\n", "--now-playing-file", str(self.item))
        source = self.connect(port)
        source.sendall("Mec\u00e1nica - Canci\u00f3n del d\u00eda\n".encode("utf-8"))
        groups = self.wait_for(lambda programme, _: programme["radiotext"] == "Mec\u00e1nica - Canci\u00f3n del d\u00eda")
        self.assertEqual(analyzer.rds_station(groups)["rtplus"]["tags"], [(1, 11, 15), (4, 0, 8)])
        self.item.write_text("Carlos Gardel - Volver\n", encoding="utf-8")
        self.wait_for(lambda programme, _: programme["radiotext"] == "Carlos Gardel - Volver")

    def test_a_port_is_closed_while_its_input_is_off(self):
        port = free_port()
        self.start(f"uecp_port={port}\nnow_playing_port={free_port()}\n")
        self.wait_for(lambda programme, _: programme["ps"] == "NEXUS FM")
        with self.assertRaises(OSError):
            socket.create_connection(("127.0.0.1", port), timeout=1)


if __name__ == "__main__":
    unittest.main()
