import unittest
from analysis import analyze
from outcomes import sample_outcomes


class Clock:
    def __init__(self): self.now = 0; self.on_sleep = lambda: None
    def time(self): return 1000 + self.now
    def monotonic(self): return self.now
    def sleep(self, seconds): self.now += seconds; self.on_sleep()


class Clip:
    def __init__(self, key="a"):
        self.key = key; self.start = 100; self.end = 120; self.db = -3; self.track = 1; self.linked = []
    def GetUniqueId(self): return self.key
    def GetStart(self, precision): return self.start
    def GetEnd(self, precision): return self.end
    def GetTrackTypeAndIndex(self): return ["audio", self.track]
    def GetProperties(self): return {"AudioVolume": self.db, "AudioVolumeEnabled": True}
    def GetLinkedItems(self): return self.linked


class Fixture:
    def __init__(self):
        self.clock = Clock(); self.clip = Clip(); self.selected = [self.clip]
        self.project = "p"; self.timeline = "t"; self.page = "edit"
    def GetProjectManager(self): return self
    def GetCurrentProject(self): return self.Project(self)
    def GetCurrentPage(self): return self.page
    class Project:
        def __init__(self, fixture): self.f = fixture
        def GetUniqueId(self): return self.f.project
        def GetCurrentTimeline(self): return Fixture.Timeline(self.f)
    class Timeline:
        def __init__(self, fixture): self.f = fixture
        def GetUniqueId(self): return self.f.timeline
        def GetSelectedClips(self): return self.f.selected
        def GetSettings(self): return {"timelineFrameRate": "23.976"}
    def capture(self, duration=1):
        return sample_outcomes(self, "fixture", duration, 4, clock=self.clock)


class OutcomeTests(unittest.TestCase):
    def test_measured_frames_tracks_and_db_keep_separate_units(self):
        f = Fixture()
        def move():
            f.clip.start += 0.5; f.clip.end += 0.5; f.clip.db += 0.25; f.clip.track += 1
        f.clock.on_sleep = move
        capture = f.capture()
        self.assertEqual(capture["stopReason"], "duration-limit")
        self.assertEqual(len(capture["samples"]), 5)
        events = [{"probe": "speed-editor-input-v1", "kind": "report", "epochMs": 1000500,
                   "reports": [{"id": 4, "keys": [47]}, {"id": 3, "flags": 1, "units": 4096},
                               {"id": 3, "flags": 1, "units": -1024}, {"id": 3, "flags": 2, "units": 2}]}]
        report = analyze(capture, {"messages": events})
        self.assertEqual(report["clips"][0]["startDeltaFrames"], 2)
        self.assertEqual(report["clips"][0]["audioDeltaDb"], 1)
        self.assertEqual(report["clips"][0]["trackDelta"], 4)
        self.assertEqual(report["wheelByFlags"]["1"]["signedUnits"], 3072)
        self.assertEqual(report["wheelByFlags"]["1"]["absoluteUnits"], 5120)
        self.assertEqual(report["wheelByFlags"]["2"]["packets"], 1)
        self.assertNotIn("framesPerUnit", report)

    def test_linked_items_and_selection_change_are_observable(self):
        f = Fixture(); f.clip.linked = [Clip("linked")]
        f.clock.on_sleep = lambda: setattr(f, "selected", [])
        capture = f.capture()
        self.assertEqual(capture["trackedIds"], ["a", "linked"])
        report = analyze(capture, [])
        self.assertTrue(report["selectionChanged"])
        self.assertFalse(report["inputObserved"])
        self.assertEqual(len(report["clips"]), 2)

    def test_empty_selection_does_not_guess_playhead_clip(self):
        f = Fixture(); f.selected = []
        capture = f.capture()
        self.assertEqual(capture["trackedIds"], [])
        self.assertEqual(capture["samples"][0]["items"], [])

    def test_missing_audio_is_unknown_not_zero_db(self):
        f = Fixture(); f.clip.db = None
        report = analyze(f.capture(), [])
        self.assertIsNone(report["clips"][0]["audioDeltaDb"])

    def test_timeline_switch_stops_without_sampling_new_project(self):
        f = Fixture(); f.clock.on_sleep = lambda: setattr(f, "timeline", "other")
        capture = f.capture()
        self.assertEqual(capture["stopReason"], "project-or-timeline-changed")
        self.assertEqual(len(capture["samples"]), 1)

    def test_identity_change_and_clip_error_stop(self):
        f = Fixture(); f.clock.on_sleep = lambda: setattr(f.clip, "key", "replacement")
        self.assertIn("tracked clip identity changed", f.capture()["stopReason"])
        f = Fixture()
        f.clip.GetProperties = lambda: None
        self.assertIn("clip properties unavailable", f.capture()["stopReason"])

    def test_limits(self):
        f = Fixture()
        for duration in [-1, 46, float("nan")]:
            with self.assertRaises(ValueError): f.capture(duration)
        f.selected = [Clip(str(i)) for i in range(17)]
        self.assertIn("exceeds 16", f.capture()["stopReason"])
        f = Fixture()
        self.assertEqual(len(f.capture(45)["samples"]), 181)

    def test_missing_input_and_truncated_exports_are_not_complete(self):
        capture = Fixture().capture()
        events = [{"probe": "speed-editor-input-v1", "kind": "armed", "epochMs": 999000, "sequence": 1},
                  {"probe": "speed-editor-input-v1", "kind": "report", "epochMs": 1000500, "sequence": 2,
                   "reports": [{"id": 3, "flags": 1, "units": 8}]},
                  {"probe": "speed-editor-input-v1", "kind": "stopped", "epochMs": 1002000, "sequence": 3,
                   "truncated": False, "cleanupErrors": []}]
        self.assertTrue(analyze(capture, events)["inputWindowBracketed"])
        self.assertFalse(analyze(capture, [events[0], events[2]])["inputWindowBracketed"])
        events[2]["truncated"] = True
        self.assertTrue(any("truncation" in note for note in analyze(capture, events)["limitations"]))
        self.assertFalse(analyze(capture, events + events)["inputWindowBracketed"])


if __name__ == "__main__":
    unittest.main()
