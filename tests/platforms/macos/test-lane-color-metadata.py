# SPDX-License-Identifier: MIT
import json
from pathlib import Path
import runpy
import unittest


adapter = runpy.run_path(str(Path(__file__).resolve().parents[3]
                             / "infrastructure/shared/resolve-lane-color-metadata.py"))
KEY = adapter["KEY"]
read = adapter["read_lane_color_metadata"]
replace = adapter["replace_lane_color_metadata"]
copy_to_duplicate = adapter["copy_lane_color_to_duplicate"]


class ResolveFixture:
    def __init__(self):
        self.metadata = {"unrelated": "retain"}
        self.writes = 0
        self.timeline_id = "timeline-a"

    def GetProjectManager(self):
        return self

    def GetCurrentProject(self):
        return self

    def GetUniqueId(self):
        return "project-a"

    def GetCurrentTimeline(self):
        return TimelineFixture(self)

    def GetThirdPartyMetadata(self, key):
        return self.metadata.get(key)

    def SetThirdPartyMetadata(self, data):
        self.writes += 1
        self.metadata.update(data)
        return True


class TimelineFixture:
    def __init__(self, resolve):
        self.resolve = resolve

    def GetUniqueId(self):
        return self.resolve.timeline_id

    def GetMediaPoolItem(self):
        return self.resolve


class LaneColorMetadataTests(unittest.TestCase):
    def test_batch_write_and_reopen_preserve_unrelated_metadata(self):
        resolve = ResolveFixture()
        paint = {"schema": 1, "swatch": {"id": "orchid"}, "opacity": 15,
                 "textureOverride": "grain"}
        payload = json.dumps({"schema": 1, "tracks": {"A1": paint, "V1": paint}})
        self.assertEqual(read(resolve, "project-a", "timeline-a"), "")
        self.assertTrue(replace(resolve, "project-a", "timeline-a", "", payload))
        reopened = ResolveFixture()
        reopened.metadata = resolve.metadata.copy()
        self.assertEqual(read(reopened, "project-a", "timeline-a"), payload)
        self.assertEqual(reopened.metadata["unrelated"], "retain")
        self.assertEqual(resolve.writes, 1)

    def test_reject_unexpected_state_without_a_write(self):
        resolve = ResolveFixture()
        payload = '{"schema":1,"tracks":{}}'
        resolve.metadata[KEY] = payload
        self.assertFalse(replace(resolve, "project-a", "timeline-a", "", payload))
        self.assertFalse(replace(resolve, "other", "timeline-a", payload, payload))
        resolve.timeline_id = "other"
        self.assertFalse(replace(resolve, "project-a", "timeline-a", payload, payload))
        self.assertFalse(replace(resolve, "project-a", "other", payload, '{"schema":2}'))
        self.assertEqual(resolve.writes, 0)

    def test_duplicate_requires_unique_remap_and_leaves_source_independent(self):
        source = ResolveFixture()
        duplicate = ResolveFixture()
        duplicate.timeline_id = "timeline-b"
        payload = '{"schema":1,"tracks":{"audio-old":{"opacity":15},"video-old":{"opacity":45}}}'
        source.metadata[KEY] = payload
        self.assertFalse(copy_to_duplicate(source.GetCurrentTimeline(), duplicate.GetCurrentTimeline(),
                                           {"audio-old": "audio-new"}))
        self.assertFalse(copy_to_duplicate(source.GetCurrentTimeline(), duplicate.GetCurrentTimeline(),
                                           {"audio-old": "same", "video-old": "same"}))
        self.assertEqual(duplicate.writes, 0)
        remap = {"audio-old": "audio-new", "video-old": "video-new"}
        self.assertTrue(copy_to_duplicate(source.GetCurrentTimeline(), duplicate.GetCurrentTimeline(), remap))
        self.assertTrue(copy_to_duplicate(source.GetCurrentTimeline(), duplicate.GetCurrentTimeline(), remap))
        original_copy = duplicate.metadata[KEY]
        self.assertEqual(json.loads(original_copy)["tracks"],
                         {"audio-new": {"opacity": 15}, "video-new": {"opacity": 45}})
        self.assertTrue(replace(duplicate, "project-a", "timeline-b", original_copy,
                                '{"schema":1,"tracks":{}}'))
        self.assertEqual(source.metadata[KEY], payload)
        self.assertFalse(copy_to_duplicate(source.GetCurrentTimeline(), duplicate.GetCurrentTimeline(), remap))


if __name__ == "__main__":
    unittest.main()
