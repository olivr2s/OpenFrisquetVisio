"""Refuser un binaire OTA ou un partitionnement incompatible."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from check_z1fix_ota import PARTITION_ENTRY, REFERENCE_PARTITIONS, verify


version = "26.12.02.2007-Z1FIX.2"
header = bytearray(36)
header[0] = 0xE9
header[12:14] = b"\x09\x00"
header[32:36] = b"\x32\x54\xCD\xAB"
image = bytes(header) + version.encode("ascii") + b"\0"
table = b"".join(PARTITION_ENTRY.pack(0x50AA, *p) for p in REFERENCE_PARTITIONS)
assert verify(image, table, version) == 0x330000

for bad_image, bad_table, bad_version in (
    (image[:12], table, version),
    (image[:32] + bytes(4) + image[36:], table, version),
    (image, table, version + "0"),
    (image, table, "26.12.02.2007"),
    (image, table[:-32], version),
    (image + bytes(0x330000), table, version),
):
    try:
        verify(bad_image, bad_table, bad_version)
    except ValueError:
        pass
    else:
        raise AssertionError("Une image OTA ou une table incompatible a été acceptée.")

print("OK : image applicative ESP32-S3, suffixe, partitions de référence et taille OTA")
