"""Vérifier et préparer le binaire OTA de la Heltec WiFi LoRa 32 V3."""

import argparse
import hashlib
import re
import struct
from pathlib import Path


ENVIRONMENT = "heltec_wifi_lora_32_V3"
APP_NAME = f"firmware-{ENVIRONMENT}.bin"
PARTITION_ENTRY = struct.Struct("<HBBII16sI")
# Table default_8MB.csv de la compilation validée, dans l'ordre de la flash.
REFERENCE_PARTITIONS = (
    (1, 0x02, 0x9000, 0x5000, b"nvs", 0),
    (1, 0x00, 0xE000, 0x2000, b"otadata", 0),
    (0, 0x10, 0x10000, 0x330000, b"app0", 0),
    (0, 0x11, 0x340000, 0x330000, b"app1", 0),
    (1, 0x82, 0x670000, 0x180000, b"spiffs", 0),
    (1, 0x03, 0x7F0000, 0x10000, b"coredump", 0),
)


def verify(image, table, version):
    if not re.fullmatch(r"[0-9]{2}\.[0-9]{2}\.[0-9]{2}\.[0-9]{4}-Z1FIX\.[1-9][0-9]*", version):
        raise ValueError(f"Version Z1FIX invalide : {version!r}")
    if (len(image) < 36 or image[0] != 0xE9 or image[12:14] != b"\x09\x00"
            or image[32:36] != b"\x32\x54\xCD\xAB"):
        raise ValueError("Le binaire attendu est une application ESP32-S3.")
    if version.encode("ascii") + b"\0" not in image:
        raise ValueError(f"Version {version} absente du binaire.")

    partitions = []
    for offset in range(0, len(table) - PARTITION_ENTRY.size + 1, PARTITION_ENTRY.size):
        magic, kind, subtype, start, size, name, flags = PARTITION_ENTRY.unpack_from(table, offset)
        if magic != 0x50AA:
            break
        partitions.append((kind, subtype, start, size, name.rstrip(b"\0"), flags))
    if tuple(partitions) != REFERENCE_PARTITIONS:
        raise ValueError("La table de partitions diffère de la référence Heltec V3.")
    limit = min(size for kind, _, _, size, _, _ in partitions if kind == 0)
    if len(image) > limit:
        raise ValueError(f"Application trop grande pour l'OTA ({len(image)} > {limit} octets).")
    return limit


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--version", required=True)
    parser.add_argument("--build-dir", type=Path, default=Path(".pio/build") / ENVIRONMENT)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    image = (args.build_dir / "firmware.bin").read_bytes()
    try:
        limit = verify(image, (args.build_dir / "partitions.bin").read_bytes(), args.version)
    except ValueError as error:
        parser.exit(1, f"{error}\n")
    checksum = hashlib.sha256(image).hexdigest()
    print(f"{ENVIRONMENT} {args.version} : {len(image)} / {limit} octets, SHA-256 {checksum}")
    if args.output:
        args.output.mkdir(parents=True, exist_ok=True)
        (args.output / APP_NAME).write_bytes(image)
        (args.output / "SHA256SUMS").write_text(f"{checksum}  {APP_NAME}\n", encoding="ascii")


if __name__ == "__main__":
    main()
