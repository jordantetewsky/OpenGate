#!/usr/bin/env python3
import json,os,runpy,subprocess,tempfile,sys
from types import SimpleNamespace as Obj
from pathlib import Path
root=Path(__file__).resolve().parents[3]
platform='windows' if '--windows' in sys.argv else 'macos'
if platform=='windows':
    subprocess.run([sys.executable,str(root/'infrastructure/shared/build-workflow-commands.py'),'--platform','windows'],check=True)
else:
    subprocess.run([sys.executable,str(root/'infrastructure/macos/build-workflow-commands.py')],check=True)
output=root/('build/'+platform+'/workflow-commands')
manifest=json.loads((output/'manifest.json').read_text())
assert len({entry['command'] for entry in manifest})==len(manifest)==34
with tempfile.TemporaryDirectory() as directory:
    old=os.environ.get('UNBOUND_LAUNCH_DIRECTORY'); os.environ['UNBOUND_LAUNCH_DIRECTORY']=directory
    try:
        calls=[]
        clip=Obj(GetTrackTypeAndIndex=lambda:['video',1],Stabilize=lambda:calls.append('stabilize') or True)
        timeline=Obj(GetSelectedClips=lambda:[clip])
        project=Obj(GetCurrentTimeline=lambda:timeline)
        resolve=Obj(GetCurrentPage=lambda:'edit',GetProjectManager=lambda:Obj(GetCurrentProject=lambda:project))
        for entry in manifest:
            runpy.run_path(str(output/entry['file']),init_globals={'resolve':resolve})
        requests=list((Path(directory)/'command-requests').glob('*.json'))
        assert len(requests)==31
        assert {json.loads(p.read_text())['command'] for p in requests}=={e['command'] for e in manifest if e['command']!='edit.inspector.stabilize' and (not e['command'].startswith('edit.audio.') or e['command'].endswith('-all-source'))}
        results=list((Path(directory)/'command-results').glob('*.json'))
        assert calls==['stabilize'] and len(results)==3
        result=next(json.loads(p.read_text()) for p in results if json.loads(p.read_text())['command']=='edit.inspector.stabilize')
        assert result['success'] and result['completed']==1 and result['command']=='edit.inspector.stabilize'
        assert not list((Path(directory)/'command-requests').glob('*.tmp'))
        # Resolve's embedded Python may lack the optional ctypes extension.
        # The request must still be published for the filesystem wake-up path.
        had_ctypes='ctypes' in sys.modules;original_ctypes=sys.modules.get('ctypes')
        sys.modules['ctypes']=None
        try:
            runpy.run_path(str(output/manifest[0]['file']))
        finally:
            if had_ctypes:sys.modules['ctypes']=original_ctypes
            else:sys.modules.pop('ctypes',None)
        fallback=list((Path(directory)/'command-requests').glob('*.json'))
        assert len(fallback)==32
        stabilize=next(e for e in manifest if e['command']=='edit.inspector.stabilize')
        # No initialized Resolve context fails explicitly; it cannot fall back to
        # a legacy registry request or to the clip underneath the playhead.
        runpy.run_path(str(output/stabilize['file']))
        results=[json.loads(p.read_text()) for p in (Path(directory)/'command-results').glob('*.json')]
        assert len(results)==4 and any(r.get('reason')=='resolve-context-unavailable' for r in results)
        assert len(list((Path(directory)/'command-requests').glob('*.json')))==32
        # Exercise generated audio wrappers against the same operation fixture,
        # including repeated fresh reads and independent per-clip wraparound.
        Clip=runpy.run_path(str(root/'tests/core/operations/test_audio_channel.py'))['Clip']
        audio_a,audio_b=Clip('a',4,4),Clip('b',2,3)
        media=Path(directory)/'fixture.wav';media.write_bytes(b'fixture availability only')
        audio_a.path=audio_b.path=str(media)
        timeline.GetSelectedClips=lambda:[audio_a,audio_b]
        next_entry=next(e for e in manifest if e['command']=='edit.audio.next-channel')
        previous_entry=next(e for e in manifest if e['command']=='edit.audio.previous-channel')
        for entry,expected in [(next_entry,(1,3)),(next_entry,(2,1)),(previous_entry,(1,3))]:
            runpy.run_path(str(output/entry['file']),init_globals={'resolve':resolve})
            assert (audio_a.channel(),audio_b.channel())==expected
        assert len(audio_a.writes)==len(audio_b.writes)==3
        audio_a.source_mapping['track_mapping']={'1':{'channel_idx':[3],'type':'mono','mute':False},'2':{'channel_idx':[4],'type':'mono','mute':False}}
        runpy.run_path(str(output/next_entry['file']),init_globals={'resolve':resolve})
        assert audio_a.channel()==3
        for command, expected in [('edit.audio.previous-channel-all-source',2),('edit.audio.next-channel-all-source',3)]:
            entry=next(e for e in manifest if e['command']==command)
            runpy.run_path(str(output/entry['file']),init_globals={'resolve':resolve})
            assert audio_a.channel()==3  # Native all-source requests must never call the API setter.
        assert len(list((Path(directory)/'command-requests').glob('*.json')))==34
        if platform=='windows':
            runpy.run_path(str(output/'OpenGate.py'))
            first=(Path(directory)/'show-controls.request').read_text()
            runpy.run_path(str(output/'OpenGate.py'))
            second=(Path(directory)/'show-controls.request').read_text()
            assert first.startswith('workflow-') and second.startswith('workflow-') and first!=second
            launches=[json.loads(line) for line in (Path(directory)/'launches.jsonl').read_text().splitlines()]
            assert [item['request'] for item in launches]==[first,second]
            assert all(item['component']=='OpenGate' and item['event']=='workflow.launch' for item in launches)
            assert len(list(Path(directory).glob('*.request')))==1
    finally:
        if old is None: os.environ.pop('UNBOUND_LAUNCH_DIRECTORY',None)
        else: os.environ['UNBOUND_LAUNCH_DIRECTORY']=old
print('PASS: 31 atomic workflow requests and three direct API commands, without recursive requests')
