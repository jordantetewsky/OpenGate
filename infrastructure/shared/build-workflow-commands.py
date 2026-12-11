#!/usr/bin/env python3
"""Build individual Resolve Workflow Integration shortcut targets (no install)."""
import json
import argparse
import runpy
from pathlib import Path
root=Path(__file__).resolve().parents[2]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--platform',choices=('macos','windows'),default='macos')
parser.add_argument('--output',type=Path)
parser.add_argument('--color-manager',action='store_true',help='Include experimental Color Manager and texture-display shortcut targets')
parser.add_argument('--swatch-palette', type=Path, help='Stage assignable targets for a saved Color Manager palette')
parser.add_argument('--previous-swatch-manifest', type=Path, help='Retain existing native workflow identities across renames')
args=parser.parse_args()
if args.previous_swatch_manifest and not args.swatch_palette:
    parser.error('--previous-swatch-manifest requires --swatch-palette')
if args.swatch_palette and not args.output:
    parser.error('--swatch-palette requires a separate --output directory for staging')
output=args.output or root/('build/'+args.platform+'/workflow-commands')
output.mkdir(parents=True,exist_ok=True)
panels=[('frameConformTimelines','Timeline'),('widgetEditInspector','Inspector'),('widgetEditSourcePlayer','Source Monitor'),
        ('widgetEditTimelinePlayer','Program Monitor'),('frameEditPageMediaPool','Media Pool'),('frameEditPageEditIndex','Index'),
        ('frameEditPageEffectsLibrary','Effects'),('frameEditPageMetadata','Metadata'),('frameEditAudioMeter','Mixer'),
        ('frameEditPageSoundLibrary','Sound Library'),('frameEditPageKeyframeEditor','Keyframes'),
        ('frameEditToolbarTop','Timeline Toolbar'),('unboundWorkspaceToolbar','Workspace Toolbar')]
commands=[('panel.toggle.'+id,'Show-Hide '+label) for id,label in panels]
commands += [('panel.expand.'+id,'Maximize-Restore '+label) for id,label in panels]
commands += [('panel.expand.hovered','Maximize-Restore Hovered Panel'),('panel.toggle.page-navigation','Show-Hide Page Navigation'),
             ('edit.timeline.fixed-playhead','Edit - Toggle Fixed Playhead'),('edit.inspector.stabilize','Edit - Stabilize')]
commands += [('panel.scale.'+operation.lower(),'Panel Content Scale-'+operation)
             for operation in ('Increase','Decrease','Reset')]
commands += [('clip-color.'+surface+'.'+operation,label+' Clip Color-'+title)
             for surface,label in [('timeline','Timeline'),('media-pool','Media Pool')]
             for operation,title in [('red','Preview Red (Temporary)'),('clear','Clear Temporary Preview')]]
if args.color_manager:
    commands += [('color-manager.open','Clips & Tracks Color Manager'),
                 ('color-display.toggle-textures','Toggle Clip Textures')]
swatches = {}
if args.swatch_palette:
    read_swatches = runpy.run_path(str(Path(__file__).with_name('swatch-workflow-commands.py')))['read_swatch_commands']
    swatches = read_swatches(args.swatch_palette, args.previous_swatch_manifest)
    commands += [(command, label) for command, (label, _) in swatches.items()]
    names = {"OpenGate - " + label + ".py" for label, _ in swatches.values()}
    if len({name.casefold() for name in names}) != len(swatches):
        parser.error('swatch workflow filenames collide on a case-insensitive volume')
    if any(path.stem.endswith("]") and path.name not in names
           for path in output.glob('OpenGate - Timeline Clip Color-*.py')):
        parser.error('stale swatch targets in output, use a fresh staging directory')
manifest=[]
for command,label in commands:
    filename='OpenGate - '+label+'.py'
    source='''# OpenGate by CineWaltz; native Workflow Integration command bridge.
import json, os, pathlib, time, uuid
base=pathlib.Path(os.environ.get("UNBOUND_LAUNCH_DIRECTORY",str(pathlib.Path.home()/"Library/Logs/OpenGate")))
directory=base/"command-requests"
directory.mkdir(parents=True,exist_ok=True)
token=str(uuid.uuid4())
temporary=directory/(token+".tmp")
temporary.write_text(json.dumps({"command":COMMAND,"issued_ms":int(time.time()*1000)}))
os.replace(temporary,directory/(token+".json"))
# Wake the GUI main queue immediately; directory watching remains a fallback.
try:
    import ctypes
    post=ctypes.CDLL(None).notify_post
    post.argtypes=[ctypes.c_char_p]
    post.restype=ctypes.c_uint32
    post(b"com.cinewaltz.opengate.command-request")
except (ImportError,AttributeError,OSError):
    pass
'''.replace('COMMAND',repr(command))
    if args.platform=='windows':
        start=source.index('    post=ctypes.CDLL(None).notify_post')
        end=source.index('except (ImportError,AttributeError,OSError):',start)
        source=source[:start]+'''    user32=ctypes.WinDLL("user32",use_last_error=True)
    register=user32.RegisterWindowMessageW
    register.argtypes=[ctypes.c_wchar_p]
    register.restype=ctypes.c_uint
    post=user32.PostMessageW
    post.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_size_t,ctypes.c_ssize_t]
    post.restype=ctypes.c_int
    message=register("OpenGate.WorkflowCommandReady.v1")
    if message: post(0xffff,message,0,0)
'''+source[end:]
    if command=='edit.inspector.stabilize':
        # Resolve supplies `resolve` in its internal Workflow Integration host.
        # Both menu and native-preset hotkey enter this one operation. Never post
        # another stabilization request to the Qt registry (which would recurse).
        operation=(root/'infrastructure/macos/selected-clip-stabilization.py').read_text()
        source='''# OpenGate by CineWaltz.
# opengate-command-route: selected-timeline-api-v1
import json, os, pathlib, time, uuid
'''+operation+'''
_started_ms=int(time.time()*1000)
try:
    import builtins
    if getattr(builtins,"_opengate_stabilizing",False):
        _result={"success":False,"reason":"stabilization-already-running"}
    else:
        builtins._opengate_stabilizing=True
        try:
            _resolve=globals().get("resolve")
            _result=stabilize_selected(_resolve) if _resolve is not None else {"success":False,"reason":"resolve-context-unavailable"}
        finally:
            builtins._opengate_stabilizing=False
except Exception as _error:
    _result={"success":False,"reason":"scripting-api-error","error_type":type(_error).__name__}
_result.update({"command":"edit.inspector.stabilize","issued_ms":int(time.time()*1000),"started_ms":_started_ms})
base=pathlib.Path(os.environ.get("UNBOUND_LAUNCH_DIRECTORY",str(pathlib.Path.home()/"Library/Logs/OpenGate")))
directory=base/"command-results"
directory.mkdir(parents=True,exist_ok=True)
token=str(uuid.uuid4())
temporary=directory/(token+".tmp")
temporary.write_text(json.dumps(_result))
os.replace(temporary,directory/(token+".json"))
'''
    if args.platform=='windows':
        source=source.replace('str(pathlib.Path.home()/"Library/Logs/OpenGate")',
            'str(pathlib.Path(os.environ.get("LOCALAPPDATA",str(pathlib.Path.home()/"AppData/Local")))/"OpenGate/Logs")')
    (output/filename).write_text(source)
    manifest.append(dict(command=command,label='OpenGate - '+label,file=filename))
    if command in swatches:
        manifest[-1]['swatch_name'] = swatches[command][1]
(output/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
if args.platform=='windows':
    # Reuse the accepted menu entry, adapting only its platform log directory.
    entry=(root/'src/platforms/macos/OpenGate.py').read_text()
    entry=entry.replace('directory = pathlib.Path.home() / "Library/Logs/OpenGate"',
        'directory = pathlib.Path(os.environ.get("UNBOUND_LAUNCH_DIRECTORY",str(pathlib.Path(os.environ.get("LOCALAPPDATA",str(pathlib.Path.home()/"AppData/Local")))/"OpenGate/Logs")))')
    (output/'OpenGate.py').write_text(entry)
print('Built',len(manifest),'individual OpenGate workflow command targets:',output)
