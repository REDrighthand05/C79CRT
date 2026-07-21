"""Minimal dependency-free C79CRT Terminal Device Protocol v3 client."""

from __future__ import annotations

import argparse
import struct
import time
from typing import BinaryIO, NamedTuple

MAGIC = 0x33545243
VERSION = 3
HEADER = struct.Struct("<IHHIIIBBHIIHH")
PIPE = r"\\.\pipe\c79crt-v3"


class Message(NamedTuple):
    type: int
    request_id: int
    text: str
    value_a: int
    value_b: int


def encode(
    message_type: int,
    text: str = "",
    *,
    request_id: int = 0,
    flags: int = 0,
    color: int = 1,
    severity: int = 0,
    value_a: int = 0,
    value_b: int = 0,
) -> bytes:
    payload = text.encode("ascii")
    if len(payload) > 512:
        raise ValueError("text exceeds the v3 512-byte limit")
    total = HEADER.size + len(payload)
    return HEADER.pack(
        MAGIC, VERSION, message_type, total, request_id, flags,
        color, severity, 0, value_a, value_b, len(payload), 0,
    ) + payload


def read_exact(stream: BinaryIO, count: int) -> bytes:
    chunks = bytearray()
    while len(chunks) < count:
        chunk = stream.read(count - len(chunks))
        if not chunk:
            raise EOFError("C79CRT pipe closed")
        chunks.extend(chunk)
    return bytes(chunks)


def decode(stream: BinaryIO) -> Message:
    header = read_exact(stream, HEADER.size)
    fields = HEADER.unpack(header)
    magic, version, message_type, total, request_id = fields[:5]
    value_a, value_b, text_length = fields[9], fields[10], fields[11]
    if magic != MAGIC or version != VERSION:
        raise ValueError("C79CRT Pipe v3 signature mismatch")
    if total != HEADER.size + text_length or text_length > 512:
        raise ValueError("invalid C79CRT frame length")
    text = read_exact(stream, text_length).decode("ascii")
    return Message(message_type, request_id, text, value_a, value_b)


def self_test() -> None:
    import io

    fixture = encode(7, "PYTHON", request_id=42, value_a=2, value_b=5)
    message = decode(io.BytesIO(fixture))
    assert message == Message(7, 42, "PYTHON", 2, 5)
    print("PASS: Python Pipe v3 codec fixture")


def run(e2e: bool = False) -> None:
    with open(PIPE, "r+b", buffering=0) as pipe:
        pipe.write(encode(1, "python-host"))  # HELLO
        ready = decode(pipe)
        if ready.type != 2:
            raise RuntimeError("terminal did not send READY")
        capabilities = decode(pipe)
        print("CAPABILITIES:", capabilities.text)
        pipe.write(encode(9))  # SNAPSHOT_BEGIN
        pipe.write(encode(6, "PYTHON HOST LINK", severity=0))
        pipe.write(encode(7, "PYTHON DEMO", value_a=40, value_b=100))
        pipe.write(encode(8, "PYTHON WARNING FIXTURE", severity=1))
        pipe.write(encode(10))  # SNAPSHOT_END
        pipe.write(encode(11, "PYTHON> "))
        if e2e:
            pipe.write(encode(3, "probe", request_id=79))  # HEARTBEAT
            heartbeat = decode(pipe)
            if heartbeat.type != 3 or heartbeat.request_id != 79:
                raise RuntimeError("terminal heartbeat response mismatch")
            pipe.write(encode(17, "e2e complete", request_id=80))  # CLOSE
            closed = decode(pipe)
            if closed.type != 17 or closed.request_id != 80:
                raise RuntimeError("terminal close acknowledgement mismatch")
            print("PASS: Python Pipe v3 live end-to-end")
            return
        print("Type one command in the CRT window.")
        while True:
            message = decode(pipe)
            if message.type == 12:
                print(f"COMMAND #{message.request_id}: {message.text}")
                break
            time.sleep(0.01)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--e2e", action="store_true")
    arguments = parser.parse_args()
    self_test() if arguments.self_test else run(arguments.e2e)
