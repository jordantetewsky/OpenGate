#!/usr/bin/env python3
"""Build individual Resolve Workflow Integration shortcut targets (no install)."""
import json
import argparse
from pathlib import Path
root=Path(__file__).resolve().parents[2]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--platform',choices=('macos','windows'),default='macos')
parser.add_argument('--output',type=Path)
parser.add_argument('--input-customization-preview',action='store_true',help='Register native keyboard targets for held Speed Editor operations on macOS')
parser.add_argument('--color-manager',action='store_true',help='Include experimental Color Manager and texture-display shortcut targets')
args=parser.parse_args()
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
if args.input_customization_preview and args.platform=='macos':
    commands += [('keyboard.preset.load','Load Keyboard Preset'),
                 ('panel.toggle.openGateGestureMonitor','Show-Hide Gesture Monitor'),
                 ('panel.expand.openGateGestureMonitor','Maximize-Restore Gesture Monitor')]
    commands += [('keyboard.held.'+id,'Speed Editor - '+label+' (Hold + Jog)')
                 for id,label in [('roll','Roll'),('trim-in','Trim In'),('trim-out','Trim Out'),('audio-level','Audio Level'),('move','Move'),('slip-source','Slip Source'),('slip-destination','Slip Destination'),
                                  ('transition-duration','Transition Duration'),('slide','Slide')]]
    commands += [('keyboard.speed-editor.'+id,'Speed Editor - '+label)
                 for id,label in [('smart-insert','Smart Insert'),('append','Append'),('ripple-overwrite','Ripple Overwrite'),
                                  ('close-up','Close Up'),('place-on-top','Place on Top'),('source-overwrite','Source Overwrite'),
                                  ('shuttle','Shuttle'),('jog','Jog'),('scroll','Scroll')]]
if args.color_manager:
    commands += [('color-manager.open','Clips & Tracks Color Manager'),
                 ('color-display.toggle-textures','Toggle Clip Textures'),
                 ('clip-color.selector','Clip Color Selector')]
    if args.platform=='macos' and args.input_customization_preview:
        commands.append(('marker-color.selector','Add-Edit Marker Color'))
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
    if command=='keyboard.preset.load':
        source=(root/'infrastructure/macos/load-keyboard-preset.py').read_text()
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
(output/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
if args.platform=='windows':
    # Reuse the accepted menu entry, adapting only its platform log directory.
    entry=(root/'src/platforms/macos/OpenGate.py').read_text()
    entry=entry.replace('directory = pathlib.Path.home() / "Library/Logs/OpenGate"',
        'directory = pathlib.Path(os.environ.get("UNBOUND_LAUNCH_DIRECTORY",str(pathlib.Path(os.environ.get("LOCALAPPDATA",str(pathlib.Path.home()/"AppData/Local")))/"OpenGate/Logs")))')
    (output/'OpenGate.py').write_text(entry)
print('Built',len(manifest),'individual OpenGate workflow command targets:',output)
