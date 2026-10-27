# OpenGate native audio planner transport. This file performs no media writes.
import json, os, pathlib, time, uuid

def dispatch_native_audio_plan(resolve, command, direction, scope, base):
    job_path = base / 'audio-channel-plan-job.json'
    try:
        job = json.loads(job_path.read_text())
    except (OSError, ValueError):
        job = None
    now = int(time.time() * 1000)
    matching = isinstance(job, dict) and job.get('command') == command
    if matching:
        # A late planner invocation must never turn cancellation into a retry.
        issued = job.get('issued_ms')
        try:
            valid_token = str(uuid.UUID(job.get('token', ''))) == job['token']
        except (ValueError, TypeError, AttributeError, KeyError):
            valid_token = False
        if (job.get('cancelled') or not valid_token or type(issued) is not int
                or not 0 <= now - issued <= 2000):
            return
    if not matching:
        # A native menu invocation enters the same Qt command registry first.
        directory = base / 'command-requests'
        directory.mkdir(parents=True, exist_ok=True)
        token = str(uuid.uuid4())
        temporary = directory / (token + '.tmp')
        temporary.write_text(json.dumps({'command': command, 'issued_ms': now}))
        os.replace(temporary, directory / (token + '.json'))
        return
    try:
        result = plan_selected_audio(resolve, direction, scope=scope)
    except Exception as error:
        result = {'success': False, 'reason': 'audio-planning-error', 'error_type': type(error).__name__}
    result.update(token=job['token'], issued_ms=int(time.time() * 1000))
    directory = base / 'audio-channel-plans'
    directory.mkdir(parents=True, exist_ok=True)
    temporary = directory / (job['token'] + '.tmp')
    temporary.write_text(json.dumps(result))
    os.replace(temporary, directory / (job['token'] + '.json'))
