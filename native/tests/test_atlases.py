"""Strict, offline validation of all bundled HFIC atlases (including optional-cache-independent art)."""
import struct
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def decode(data):
    if len(data) < 12 or data[:4] != b"HFIC":
        raise ValueError("invalid HFIC header")
    version, count = struct.unpack_from("<II", data, 4)
    if version not in (1, 2) or count == 0:
        raise ValueError("invalid HFIC version/count")
    pos = 12
    entries = {}
    for index in range(count):
        if pos + 2 > len(data):
            raise ValueError(f"missing entry {index}")
        kind, length = data[pos:pos + 2]
        pos += 2
        header_size = 5 if version == 2 else 4
        if not length or pos + length + header_size > len(data):
            raise ValueError(f"invalid entry name/header {index}")
        name = data[pos:pos + length].decode("utf-8")
        pos += length
        width, height = struct.unpack_from("<HH", data, pos)
        channels = data[pos + 4] if version == 2 else 1
        pos += header_size
        key = (kind, name)
        if key in entries or not (0 < width <= 1024 and 0 < height <= 1024) or channels not in (1, 4):
            raise ValueError(f"duplicate or invalid sprite {key}")
        size = width * height * channels
        if pos + size > len(data):
            raise ValueError(f"truncated sprite {key}")
        entries[key] = any(data[pos + channels - 1:pos + size:channels])
        pos += size
    if pos != len(data):
        raise ValueError("trailing atlas bytes")
    return entries


class AtlasTests(unittest.TestCase):
    def test_shipped_atlases(self):
        required = ("weapon-pages.bin", "equipment-icons.bin", "booster-icons.bin",
                    "faction-emblems.bin", "enemy-portraits.bin")
        all_entries = {}
        for filename in required:
            with self.subTest(atlas=filename):
                entries = decode((ROOT / "assets" / filename).read_bytes())
                self.assertTrue(any(entries.values()), filename)
                all_entries.update(entries)
        for name in ("terminids", "automatons", "illuminate", "super_earth"):
            self.assertTrue(all_entries.get((7, name)), name)
        self.assertTrue(all_entries.get((10, "AR-23 Liberator")))
        for level in range(1, 11):
            self.assertTrue(all_entries.get((8, str(level))), level)
        self.assertEqual((ROOT / "assets" / "logo.rgba").stat().st_size, 48 * 48 * 4)

    def test_validator_rejects_corruption(self):
        entry = b"\x07\x01a\x01\x00\x01\x00\x04\xff\xff\xff\xff"
        header = b"HFIC" + struct.pack("<II", 2, 1)
        self.assertEqual(decode(header + entry), {(7, "a"): True})
        for corrupted in (b"", header + entry[:-1], header + entry + b"x",
                          b"HFIC" + struct.pack("<II", 2, 2) + entry * 2):
            with self.subTest(data=corrupted), self.assertRaises(ValueError):
                decode(corrupted)


if __name__ == "__main__":
    unittest.main(verbosity=2)
