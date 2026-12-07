"""Exercise the real bridge against a tiny local MQTT 3.1.1 fixture. No key input."""
import json
import queue
import socket
import struct
import subprocess
import sys
import tempfile
import threading
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DLL = ROOT / "pc/StarfieldBridge/bin/Release/net10.0/StarfieldBridge.dll"


def packet(header, body=b""):
    size = len(body)
    encoded = bytearray([header])
    while True:
        value = size % 128
        size //= 128
        encoded.append(value | (128 if size else 0))
        if not size:
            return bytes(encoded) + body


class Broker:
    def __init__(self):
        self.server = socket.socket()
        self.server.bind(("127.0.0.1", 0))
        self.port = self.server.getsockname()[1]
        self.server.listen()
        self.server.settimeout(0.2)
        self.client = None
        self.statuses = queue.Queue()
        self.ready = threading.Event()
        self.stop = threading.Event()
        self.error = None
        self.thread = threading.Thread(target=self.run, daemon=True)
        self.thread.start()

    def receive(self, count):
        data = bytearray()
        while len(data) < count:
            chunk = self.client.recv(count - len(data))
            if not chunk:
                raise ConnectionError("Disconnected")
            data.extend(chunk)
        return data

    def run(self):
        while not self.stop.is_set():
            try:
                if self.client is None:
                    try:
                        self.client, _ = self.server.accept()
                        self.client.settimeout(0.2)
                    except socket.timeout:
                        continue
                try:
                    header = self.receive(1)[0]
                except socket.timeout:
                    continue
                remaining, multiplier = 0, 1
                while True:
                    value = self.receive(1)[0]
                    remaining += (value & 127) * multiplier
                    multiplier *= 128
                    if value < 128:
                        break
                body = self.receive(remaining)
                kind = header >> 4
                if kind == 1:
                    self.client.sendall(packet(0x20, b"\x00\x00"))
                elif kind == 8:
                    self.client.sendall(packet(0x90, body[:2] + b"\x00"))
                    self.ready.set()
                elif kind == 3:
                    length = struct.unpack("!H", body[:2])[0]
                    topic = body[2:2 + length].decode()
                    payload = body[2 + length:].decode()
                    if topic.endswith("/status"):
                        self.statuses.put(payload)
                elif kind == 12:
                    self.client.sendall(packet(0xD0))
                elif kind == 14:
                    self.client.close()
                    self.client = None
            except (ConnectionError, OSError):
                if self.client:
                    self.client.close()
                self.client = None
            except Exception as error:
                self.error = error
                self.stop.set()

    def publish(self, payload, retained=False):
        topic = b"starfield/paper01/command"
        self.client.sendall(packet(0x31 if retained else 0x30,
                                  struct.pack("!H", len(topic)) + topic + payload.encode()))

    def expect(self, value):
        actual = self.statuses.get(timeout=5)
        if actual != value:
            raise AssertionError(f"Expected {value!r}, received {actual!r}")

    def silent(self):
        try:
            value = self.statuses.get(timeout=0.25)
            raise AssertionError(f"Unexpected response: {value}")
        except queue.Empty:
            pass

    def close(self):
        self.stop.set()
        self.thread.join(timeout=2)
        if self.client:
            self.client.close()
        self.server.close()


def main():
    if not DLL.is_file():
        raise RuntimeError("Build the bridge in Release first.")
    broker = Broker()
    try:
        with tempfile.TemporaryDirectory(prefix="starfield-test-") as temporary:
            path = Path(temporary) / "bridge.json"
            path.write_text(json.dumps({"Host": "127.0.0.1", "Port": broker.port}), encoding="utf-8")
            process = subprocess.Popen(["dotnet", str(DLL), "--config", str(path)],
                                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            try:
                if not broker.ready.wait(10):
                    raise AssertionError("Bridge did not subscribe")
                broker.publish("1 6 6 6 5 6 0", retained=True)
                broker.silent()
                broker.publish("2 12 12 8 12 7 10")
                broker.silent()
                broker.publish("3 6 6 6 5 6 0")
                broker.expect("3 working")
                broker.expect("3 preview")
                broker.publish("3 0 0 0 0 0 0")
                broker.expect("3 preview")  # same ID cannot cause another macro
                broker.silent()
                broker.publish("4 0 0 0 0 0 0")
                broker.expect("4 working")
                broker.expect("4 preview")
                broker.ready.clear()
                broker.client.shutdown(socket.SHUT_RDWR)
                if not broker.ready.wait(10):
                    raise AssertionError("Bridge did not reconnect and resubscribe")
                broker.silent()  # reconnect never replays input
                broker.publish("5 0 0 0 12 7 10")
                broker.expect("5 working")
                broker.expect("5 preview")
                if broker.error:
                    raise broker.error
                print("PASS: MQTT subscribe, retained / over-budget rejection, status, deduplication and reconnect. No keys sent.")
            finally:
                process.terminate()
                process.communicate(timeout=10)
    finally:
        broker.close()


if __name__ == "__main__":
    try:
        main()
    except Exception as error:
        print(f"FAIL: {error}", file=sys.stderr)
        sys.exit(1)
