"""Decode one 18-byte TA86 record emitted by the C3 bridge. Python 3.9+."""
import argparse
import re


def decode(sensor, raw):
    if not re.fullmatch(r"1[0-9A-F]{4}", sensor):
        raise ValueError("expected a five-character ID starting with 1")
    if not re.fullmatch(r"[0-9a-fA-F]{36}", raw):
        raise ValueError("expected 18 bytes in hex")
    b = bytes.fromhex(raw)
    if b.startswith(bytes.fromhex("0067F911D996690800200C9A66")):
        suffix = b[13:15].hex().upper()
        temp, pressure = b[15] & 127, b[16]
    elif re.fullmatch(rb"8A0F[0-9A-F]{10}", b[:14]):
        suffix = b[4:8].decode("ascii")
        pressure, temp = int(b[8:10], 16), int(b[10:12], 16)
    else:
        raise ValueError("unknown record")
    if suffix != sensor[1:] or pressure == 255:
        raise ValueError("ID mismatch or invalid pressure")
    # Replicate the dashboard's truncation to tenths of a psi.
    psi = int(pressure * 25 / 6.894757293) / 10
    return psi, temp - 40 if temp < 127 else None


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("sensor")
    parser.add_argument("raw")
    args = parser.parse_args()
    try:
        psi, temp = decode(args.sensor, args.raw)
    except ValueError as exc:
        parser.error(str(exc))
    print(f"{psi:.1f} psi | {temp if temp is not None else 'N/A'} °C")
