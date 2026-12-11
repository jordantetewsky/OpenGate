from pathlib import Path
import runpy
from types import SimpleNamespace
import unittest

probe = runpy.run_path(str(Path(__file__).resolve().parents[3] /
                           "infrastructure/macos/mediapoolpaintprobe.py"))
KEY = probe["KEY"]
apply_probe = probe["apply_probe"]
read_paint = probe["read_paint"]
PAINT = {"id": "mint", "name": "Mint", "hex": "#75D4BD", "finish": "grain"}


class Source:
    def __init__(self):
        self.color = ""
        self.metadata = {"other": "unchanged"}
        self.reject_metadata = False

    def GetUniqueId(self):
        return "owned-source"

    def GetClipColor(self):
        return self.color

    def SetClipColor(self, color):
        self.color = color
        return True

    def ClearClipColor(self):
        return self.SetClipColor("")

    def GetThirdPartyMetadata(self, key=None):
        return dict(self.metadata) if key is None else self.metadata.get(key, "")

    def SetThirdPartyMetadata(self, data):
        if self.reject_metadata:
            return False
        self.metadata.update(data)
        return True


class SourcePaintChecks(unittest.TestCase):
    def setUp(self):
        self.item = Source()
        self.pool = SimpleNamespace(GetSelectedClips=lambda: [self.item])
        self.scope = SimpleNamespace(require_current=lambda: None,
                                     project=SimpleNamespace(GetMediaPool=lambda: self.pool))

    def test_source_paint_and_native_fallback(self):
        record = apply_probe(self.scope, "owned-source", PAINT, "Green")
        self.assertEqual(record, read_paint(self.item))
        self.assertEqual(record["paint"], PAINT)
        self.assertEqual(self.item.GetClipColor(), "Green")
        self.assertEqual(self.item.metadata["other"], "unchanged")
        self.item.SetClipColor("Blue")
        self.assertIsNone(read_paint(self.item))
        self.assertIn(KEY, self.item.metadata)

    def test_mismatched_identity_does_not_write(self):
        with self.assertRaisesRegex(RuntimeError, "differs"):
            apply_probe(self.scope, "different-source", PAINT, "Green")
        self.assertEqual(self.item.metadata, {"other": "unchanged"})
        self.assertEqual(self.item.color, "")

    def test_rejected_metadata_restores_native_color(self):
        self.item.reject_metadata = True
        with self.assertRaisesRegex(RuntimeError, "read back"):
            apply_probe(self.scope, "owned-source", PAINT, "Green")
        self.assertEqual(self.item.color, "")
        self.assertEqual(self.item.metadata, {"other": "unchanged"})


if __name__ == "__main__":
    unittest.main()
