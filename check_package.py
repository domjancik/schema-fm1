"""Offline checks for this project's two-entry development FWSC container."""
import binascii
import hashlib
from pathlib import Path
import struct
import sys


def require(ok, field):
    if not ok:
        raise ValueError(field)


def decode(block):
    mask = 65535
    out = bytearray()
    for x in block:
        out.append(x ^ (mask & 255))
        mask = (
            (mask << 1) ^ (0x1021 if mask & 32768 else 0)
        ) & 65535
    return out


def verify(raw):
    marks = raw[47:960:48]
    identity = bytes((v-i-1) % 256 for i,v in enumerate(marks) if v != 125)
    require(identity == b"FM-1_8400", "identity")
    data = b"".join(raw[i:i+47] for i in range(0,960,48)) + raw[960:]
    head = decode(data[:64])
    crc, table_crc, size, count = struct.unpack_from("<HHIH", head)
    require(head[16:22] == b"AC791N" and size == len(data) and count == 2, "target")
    require(binascii.crc_hqx(head[2:],0) == crc, "header CRC")
    require(binascii.crc_hqx(data[64:224],0) == table_crc, "directory CRC")
    end = 1024
    names = []
    for i in range(2):
        entry = decode(data[64+i*80:144+i*80])
        _, index, expected, _, at, length = struct.unpack_from("<HHHHII",entry)
        require(index == i and at >= end and length and at+length <= size,"extent")
        end = at + length
        require(binascii.crc_hqx(data[at:end],0) == expected, "payload CRC")
        names.append(entry[64:].split(b"\0")[0].decode())
    require(set(names)=={"flash.bin","ota.bin"} and end==size,"entries")
    return names


if __name__ == "__main__":
    raw = Path(sys.argv[1]).read_bytes()
    print("AC791N FM-1_8400", verify(raw), len(raw), hashlib.sha256(raw).hexdigest())
    for offset in (0, 47, 100, 1024+20, len(raw)-1):
        broken = bytearray(raw)
        broken[offset] ^= 1
        try:
            verify(broken)
        except ValueError:
            continue
        raise RuntimeError(f"missed corruption at {offset}")
    print("Rejected all five corrupt copies")
