"""Pure synthetic Mach-O tests. No application or process access."""
import copy
import hashlib
import json
from pathlib import Path
import struct
import tempfile
import unittest
from image_guard import configuration, verify_image


class ImageGuardTests(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.addCleanup(self.folder.cleanup)
        self.path = Path(self.folder.name) / "mock-image"
        self.image = bytearray(256)
        struct.pack_into("<IIIIIIII", self.image, 0, 0xFEEDFACF, 0x100000C, 0, 2, 2, 96, 0, 0)
        struct.pack_into("<II", self.image, 32, 0x1B, 24)
        self.image[40:56] = bytes(range(16))
        struct.pack_into("<II16sQQQQIIII", self.image, 56, 0x19, 72, b"__TEXT", 0x100000000, 256, 0, 256, 7, 5, 0, 0)
        self.image[128:132] = b"CODE"
        self.config = {"sha256": hashlib.sha256(self.image).hexdigest(), "uuid": bytes(range(16)).hex(),
                       "guards": [{"name": "fixture", "address": "0x100000080", "hex": b"CODE".hex()}]}

    def verify(self, image=None, config=None):
        self.path.write_bytes(self.image if image is None else image)
        return verify_image(self.config if config is None else config, self.path)

    def test_retained_configuration_and_bounds(self):
        value = configuration(Path(__file__).with_name("input-guards.json"))
        self.assertEqual(len(value["guards"]), 14)
        for mutate in [lambda item: item["limits"].update(records=100001),
                       lambda item: item["guards"][0].update(sha256="00" * 32),
                       lambda item: item["selectedKeys"].update({"4": "OTHER"})]:
            altered = copy.deepcopy(value)
            mutate(altered)
            self.path.write_text(json.dumps(altered))
            with self.assertRaises(ValueError):
                configuration(self.path)

    def test_thin_and_fat_exact_slice(self):
        self.assertEqual(self.verify()["sliceOffset"], 0)
        fat = struct.pack(">IIiiIII", 0xCAFEBABE, 1, 0x100000C, 0, 4096, len(self.image), 12)
        fat = fat.ljust(4096, b"\0") + self.image
        self.assertEqual(self.verify(fat)["sliceOffset"], 4096)

    def test_mismatched_identity_and_code_fail(self):
        for field, value in [("sha256", "00" * 32), ("uuid", "00" * 16),
                             ("guards", [{"name": "fixture", "address": "0x100000080", "hex": "01020304"}])]:
            altered = copy.deepcopy(self.config)
            altered[field] = value
            with self.assertRaises(ValueError):
                self.verify(config=altered)

    def test_segment_and_slice_bounds(self):
        struct.pack_into("<Q", self.image, 56 + 48, 4096)
        self.config["sha256"] = hashlib.sha256(self.image).hexdigest()
        with self.assertRaisesRegex(ValueError, "segment outside slice"):
            self.verify()
        with self.assertRaisesRegex(ValueError, "slice out of bounds"):
            self.verify(struct.pack(">IIiiIII", 0xCAFEBABE, 1, 0x100000C, 0, 4096, 256, 12))

    def test_duplicate_arm64_slice_is_rejected(self):
        fat = struct.pack(">II", 0xCAFEBABE, 2) + 2 * struct.pack(">iiIII", 0x100000C, 0, 4096, 256, 12)
        with self.assertRaisesRegex(ValueError, "not unique"):
            self.verify(fat.ljust(4096, b"\0") + self.image)


if __name__ == "__main__":
    unittest.main()
