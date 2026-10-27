"""Behavior checks of the production operation with an explicit native API fake."""
import importlib.util
import json
import sys
from pathlib import Path
from types import SimpleNamespace as Obj
import unittest

root = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(root/'src/core/operations'))
import audio_channel_plan as planning
spec = importlib.util.spec_from_file_location('audio_channel', root/'src/core/operations/audio_channel.py')
operation = importlib.util.module_from_spec(spec)
spec.loader.exec_module(operation)


class Clip:
    def __init__(self, identity, channel=1, count=4, kind='audio'):
        self.identity, self.kind = identity, kind
        self.mapping = {'embedded_audio_channels': count, 'linked_audio': {},
                        'track_mapping': {'1': {'channel_idx': [channel], 'mute': False, 'type': 'mono'}}}
        self.source_mapping = {"embedded_audio_channels": count, "linked_audio": {},
                               "track_mapping": {str(i): {"channel_idx": [i], "mute": False, "type": "mono"} for i in range(1, count + 1)}}
        self.writes = []
        self.path = '/available.wav'
        self.reject = False
        self.stale = False
    def GetUniqueId(self): return self.identity
    def GetTrackTypeAndIndex(self): return [self.kind, 1]
    def GetMediaPoolItem(self): return Obj(GetClipProperty=lambda name: self.path, GetAudioMapping=lambda: json.dumps(self.source_mapping))
    def GetSourceAudioChannelMapping(self): return json.dumps(self.mapping)
    def SetSourceAudioChannelMapping(self, value):
        self.writes.append(json.loads(value))
        if self.reject: return False
        if not self.stale: self.mapping.update(json.loads(value))
        return True
    def channel(self): return self.mapping['track_mapping']['1']['channel_idx'][0]


class AudioChannelTests(unittest.TestCase):
    def setUp(self):
        self.selected = []
        timeline = Obj(GetSelectedClips=lambda: self.selected, GetUniqueId=lambda:"timeline-1")
        project = Obj(GetCurrentTimeline=lambda: timeline, GetUniqueId=lambda:"project-1")
        self.resolve = Obj(GetCurrentPage=lambda:'edit', GetProjectManager=lambda:Obj(GetCurrentProject=lambda:project))
    def run_command(self, direction):
        return operation.cycle_selected_audio(self.resolve, direction, lambda path:path == '/available.wav')
    def test_native_plan_is_read_only_and_independent_per_instance(self):
        a, b, video = Clip('a', 3, 5), Clip('b', 5, 5), Clip('v', kind='video')
        self.selected = [a, b, video]
        for clip in self.selected:
            clip.SetSourceAudioChannelMapping = lambda value: self.fail('planning called a setter')
        plan = planning.plan_selected_audio(self.resolve, 1, lambda path: True)
        self.assertEqual([(i['item_id'], i['before'], i['after']) for i in plan['items']], [('a',3,4),('b',5,1)])
        self.assertEqual((plan['phase'],plan['changed'],plan['video_selected']),('plan-only',0,1))
        self.assertEqual([a.channel(),b.channel()],[3,5])
        self.assertEqual((plan['project_id'],plan['timeline_id']),('project-1','timeline-1'))
        json.dumps(plan)  # Transport contains data, never retained native handles.
        a.mapping['track_mapping']['1']['channel_idx'] = [1]
        fresh = planning.plan_selected_audio(self.resolve, -1, lambda path: True)
        self.assertEqual(fresh['items'][0]['after'],5)
        self.assertEqual(plan['items'][0]['before'],3)
    def test_native_plan_preserves_exclusions_and_rejects_ambiguous_selection(self):
        a = Clip('a',2,5); self.selected=[a]
        a.source_mapping['track_mapping']={str(i):{'channel_idx':[i],'mute':False,'type':'mono'} for i in (3,4,5)}
        original=json.dumps(a.source_mapping)
        for direction, target in ((1,3),(-1,5)):
            plan=planning.plan_selected_audio(self.resolve,direction,lambda path:True,scope='skip-excluded')
            self.assertEqual(plan['items'][0]['after'],target)
        self.assertEqual(json.dumps(a.source_mapping),original)
        self.assertEqual(a.writes,[])
        self.selected=[a,Clip('a')]
        self.assertEqual(planning.plan_selected_audio(self.resolve,1)['reason'],'ambiguous-audio-selection')
    def test_directions_wrap_and_repeated_fresh_reads(self):
        item = Clip('a'); self.selected = [item]
        for direction, expected in [(1,2),(1,3),(1,4),(1,1),(-1,4),(-1,3),(-1,2),(-1,1)]:
            self.assertEqual(self.run_command(direction)['changed'],1)
            self.assertEqual(item.channel(),expected)
        item.mapping['track_mapping']['1']['channel_idx']=[3]
        self.run_command(1); self.assertEqual(item.channel(),4)
        self.assertEqual(self.selected,[item])
    def test_independent_multiselection_and_video_and_unselected_isolation(self):
        a,b,c,video,other = Clip('a',3,5),Clip('b',5,5),Clip('c',2,2),Clip('v',kind='video'),Clip('other')
        self.selected=[a,b,c,video]
        result=self.run_command(1)
        self.assertEqual([a.channel(),b.channel(),c.channel()],[4,1,1])
        self.assertEqual((result['changed'],result['video_selected']),(3,1))
        self.assertEqual(video.writes+other.writes,[])
    def test_active_timeline_resolved_again_each_invocation(self):
        # Two instances can share a source while belonging to different timelines.
        # No project-wide enumeration or cached item may decide the next target.
        shared_media = Obj(GetClipProperty=lambda name: '/available.wav')
        first, second, unselected = Clip('first', 3, 5), Clip('second', 1, 5), Clip('unselected', 4, 5)
        for clip in (first, second, unselected):
            clip.GetMediaPoolItem = lambda: shared_media
        timelines = [Obj(GetSelectedClips=lambda: [first]), Obj(GetSelectedClips=lambda: [second])]
        active = [0]
        project = Obj(GetCurrentTimeline=lambda: timelines[active[0]])
        self.resolve.GetProjectManager = lambda: Obj(GetCurrentProject=lambda: project)
        self.assertEqual(self.run_command(1)['changed'], 1)
        self.assertEqual([first.channel(), second.channel(), unselected.channel()], [4, 1, 4])
        active[0] = 1
        self.assertEqual(self.run_command(-1)['changed'], 1)
        self.assertEqual([first.channel(), second.channel(), unselected.channel()], [4, 5, 4])
        self.assertEqual([len(c.writes) for c in (first, second, unselected)], [1, 1, 0])

    def test_skip_excluded_uses_source_configuration_without_writing_it(self):
        item = Clip('a', 3, 5); self.selected = [item]
        item.source_mapping['track_mapping'] = {str(i): {'channel_idx': [i], 'mute': False, 'type': 'mono'} for i in [3, 4, 5]}
        before = json.dumps(item.source_mapping)
        for direction, expected in [(-1,5),(1,3),(1,4),(1,5),(1,3)]:
            result = operation.cycle_selected_audio(self.resolve, direction, lambda p: True, scope='skip-excluded')
            self.assertEqual(result['changed'], 1); self.assertEqual(item.channel(), expected)
        self.assertEqual(json.dumps(item.source_mapping), before)
        # All-source can reach excluded channels without rewriting exclusions.
        self.assertEqual(self.run_command(-1)['changed'], 1); self.assertEqual(item.channel(), 2)
        result = operation.cycle_selected_audio(self.resolve, -1, lambda p: True, scope='skip-excluded')
        self.assertEqual(item.channel(), 5); self.assertEqual(result['changed'], 1)
        item.source_mapping['track_mapping'] = {'1': {'channel_idx': [4], 'mute': False, 'type': 'mono'}}
        operation.cycle_selected_audio(self.resolve, 1, lambda p: True, scope='skip-excluded')
        self.assertEqual(item.channel(), 4)  # fresh source configuration, not cached eligibility
        result = operation.cycle_selected_audio(self.resolve, 1, lambda p: True, scope='skip-excluded')
        self.assertEqual(result['reasons'], {'single-eligible-channel': 1})
    def test_skip_excluded_does_not_guess_for_unsupported_source_configuration(self):
        item = Clip('a', 3, 5); self.selected = [item]
        item.source_mapping['track_mapping'] = {'1': {'channel_idx': [3,4], 'type': 'stereo'}}
        result = operation.cycle_selected_audio(self.resolve, 1, lambda p: True, scope='skip-excluded')
        self.assertEqual(result['reasons'], {'source-configuration-unsupported': 1})
        self.assertEqual(item.writes, [])
        self.assertEqual(operation.cycle_selected_audio(self.resolve, 1, scope='guess')['reason'], 'invalid-channel-scope')

    def test_skips_preserve_mapping_and_mute(self):
        mono,offline,stereo,linked,zero=Clip('m',1,1),Clip('o'),Clip('s'),Clip('l'),Clip('z',0)
        offline.path='/missing.wav'
        stereo.mapping['track_mapping']['1'].update(type='stereo',channel_idx=[1,2])
        linked.mapping['linked_audio']={'1':{'channels':2}}
        good=Clip('good');good.mapping['track_mapping']['1']['mute']=True
        self.selected=[mono,offline,stereo,linked,zero,good]
        result=self.run_command(1)
        self.assertEqual((result['changed'],result['skipped']),(1,5))
        self.assertTrue(good.mapping['track_mapping']['1']['mute'])
        self.assertEqual(sum(len(c.writes) for c in self.selected),1)
    def test_ambiguity_rejects_before_any_write(self):
        a,b=Clip('same'),Clip('same'); self.selected=[a,b]
        self.assertEqual(self.run_command(1)['reason'],'ambiguous-audio-selection')
        self.assertEqual(a.writes+b.writes,[])
    def test_failure_counts_and_readback(self):
        a,b,c=Clip('a'),Clip('b'),Clip('c');a.reject=True;b.stale=True
        self.selected=[a,b,c]
        result=self.run_command(1)
        self.assertEqual((result['failed'],result['changed']),(2,1))
        self.assertFalse(result['success'])
        self.assertEqual(len(a.writes),1)
    def test_empty_one_channel_and_page(self):
        self.assertEqual(self.run_command(1)['reason'],'no-selected-audio-clips')
        self.selected=[Clip('one',1,1)]
        self.assertEqual(self.run_command(-1)['reasons'],{'single-channel-source':1})
        self.resolve.GetCurrentPage=lambda:'cut'
        self.assertEqual(self.run_command(1)['reason'],'edit-page-required')
        self.assertEqual(self.run_command(0)['reason'],'invalid-direction')

if __name__ == '__main__': unittest.main()
