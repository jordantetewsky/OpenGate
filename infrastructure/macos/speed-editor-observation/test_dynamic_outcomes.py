"""Behavior checks for split/reselection-safe timeline measurement."""
import unittest
from test_outcomes import Fixture, Clip


class DynamicOutcomeTests(unittest.TestCase):
    def fixture(self):
        f = Fixture()
        f.Timeline.GetTrackCount = lambda timeline, kind: 1 if kind == "audio" else 0
        return f

    def test_split_created_clip_remains_visible_without_selection(self):
        f = self.fixture(); child = Clip("split-child"); child.start = 110
        def change():
            f.selected = []
            if child not in f.track_items:
                f.clip.end = 110; f.track_items.append(child)
            else:
                child.start += 2; child.end += 2
        f.clock.on_sleep = change
        result = f.capture(policy="timeline-clips")
        self.assertEqual(result["stopReason"], "duration-limit")
        self.assertEqual(result["baselineTrackedIds"], ["a"])
        self.assertEqual(result["trackedIds"], ["a", "split-child"])
        self.assertEqual(result["samples"][1]["appearedIds"], ["split-child"])
        self.assertEqual(result["samples"][-1]["items"][1]["startFrame"], 116)
        self.assertEqual(result["samples"][-1]["selectedIds"], [])

    def test_removed_clip_is_reported_without_reading_stale_object(self):
        f = self.fixture()
        def remove():
            f.track_items = []; f.selected = []
            f.clip.GetProperties = lambda: (_ for _ in ()).throw(RuntimeError("stale"))
        f.clock.on_sleep = remove
        result = f.capture(policy="timeline-clips")
        self.assertEqual(result["stopReason"], "duration-limit")
        self.assertEqual(result["samples"][1]["disappearedIds"], ["a"])
        self.assertEqual(result["samples"][1]["items"], [])

    def test_inventory_limit_stops_explicitly(self):
        f = self.fixture(); f.track_items = [Clip(str(i)) for i in range(257)]
        self.assertIn("exceeds 256", f.capture(policy="timeline-clips")["stopReason"])


if __name__ == "__main__":
    unittest.main()
