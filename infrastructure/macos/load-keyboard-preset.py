"""Load a keyboard preset through Resolve's internal scripting host."""
import json
import os
import pathlib
import time
import uuid

base = pathlib.Path(os.environ.get('UNBOUND_LAUNCH_DIRECTORY', str(pathlib.Path.home() / 'Library/Logs/OpenGate')))
request = base / 'keyboard-preset.request'
try:
    data = json.loads(request.read_text())
    request.unlink()
    token = str(uuid.UUID(data['token']))
    name = data['name']
except (OSError, ValueError, KeyError, TypeError):
    data = None
if data is not None:
    result = {'success': False, 'error': 'Resolve could not load the keyboard preset.'}
    try:
        if abs(int(time.time() * 1000) - data['issued_ms']) > 10000:
            result['error'] = 'The keyboard preset request expired.'
        elif name not in resolve.GetKeyboardPresetList():
            result['error'] = 'The keyboard preset is unavailable.'
        elif resolve.LoadKeyboardPreset(name) and resolve.GetCurrentKeyboardPreset() == name:
            result = {'success': True, 'active': name}
    except Exception as error:
        result['error'] = str(error)
    destination = base / ('keyboard-preset-' + token + '.json')
    temporary = destination.with_suffix('.tmp')
    temporary.write_text(json.dumps(result))
    os.replace(temporary, destination)
