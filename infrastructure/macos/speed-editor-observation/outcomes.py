"""Read-only, bounded Resolve timeline outcome sampling; never starts on import.

Designed for the Resolve connector: append `result = sample_outcomes(resolve,
"move-slow-right")` to this source after the operator is ready. API 21.1.1.
Samples are not atomic and do not establish per-wheel-packet latency or causality.
"""
import math
import time


def number(value):
    return value if isinstance(value, (int, float)) and not isinstance(value, bool) and math.isfinite(value) else None


def identity(obj):
    value = obj.GetUniqueId() if obj else None
    if not isinstance(value, str) or not value:
        raise ValueError("object identity unavailable")
    return value


def clip_snapshot(item):
    track = item.GetTrackTypeAndIndex()
    props = item.GetProperties()
    if not isinstance(track, (list, tuple)) or len(track) != 2 or not isinstance(props, dict):
        raise ValueError("clip properties unavailable")
    return {
        "id": identity(item), "startFrame": number(item.GetStart(True)),
        "endFrame": number(item.GetEnd(True)), "trackType": track[0],
        "trackIndex": number(track[1]), "audioVolumeDb": number(props.get("AudioVolume")),
        "audioVolumeEnabled": props.get("AudioVolumeEnabled"),
    }


def sample_outcomes(resolve, trial, duration_s=30, rate_hz=4, *, clock=time):
    """Track baseline selected clips plus their linked items, without selection writes.

    Empty selection is retained as an explicit baseline, not silently substituted
    with the playhead clip. No project/media names, paths or thumbnails are read.
    Clock injection is solely for deterministic offline checks.
    """
    if not isinstance(trial, str) or not trial.strip() or len(trial) > 80:
        raise ValueError("trial must be a short nonempty label")
    if number(duration_s) is None or not 0 <= duration_s <= 45:
        raise ValueError("duration must be 0..45 seconds")
    if number(rate_hz) is None or not 1 <= rate_hz <= 4:
        raise ValueError("sampling rate must be 1..4 Hz")
    result = {"schema": "speed-editor-outcomes-v1", "trial": trial,
              "rateHz": rate_hz, "samples": [], "stopReason": None,
              "limitations": ["non-atomic API snapshots", "selected and linked baseline clips only",
                              "not a gesture latency measurement", "input/output correlation is not causation"]}
    try:
        manager = resolve.GetProjectManager()
        project = manager.GetCurrentProject()
        timeline = project.GetCurrentTimeline() if project else None
        project_id, timeline_id = identity(project), identity(timeline)
        result.update(projectId=project_id, timelineId=timeline_id)
        settings = timeline.GetSettings()
        result["timelineFrameRate"] = settings.get("timelineFrameRate") if isinstance(settings, dict) else None
        selected = timeline.GetSelectedClips()
        if not isinstance(selected, list) or len(selected) > 16:
            raise ValueError("selection unavailable or exceeds 16 clips")
        tracked = {identity(item): item for item in selected}
        result["baselineSelectedIds"] = list(tracked)
        for item in selected:
            linked = item.GetLinkedItems()
            if not isinstance(linked, list) or len(linked) > 32:
                raise ValueError("linked clip list unavailable or exceeds bound")
            for other in linked:
                tracked[identity(other)] = other
            if len(tracked) > 32:
                raise ValueError("tracked clips exceed 32")
        result["trackedIds"] = list(tracked)
        start = clock.monotonic()
        while len(result["samples"]) < 181:
            sample = {"epochStartMs": clock.time() * 1000}
            current_project = manager.GetCurrentProject()
            if identity(current_project) != project_id or identity(current_project.GetCurrentTimeline()) != timeline_id:
                result["stopReason"] = "project-or-timeline-changed"
                break
            current_selection = timeline.GetSelectedClips()
            if not isinstance(current_selection, list) or len(current_selection) > 16:
                raise ValueError("selection unavailable or exceeds 16 clips")
            sample.update(page=resolve.GetCurrentPage(), selectedIds=[identity(i) for i in current_selection],
                          items=[clip_snapshot(i) for i in tracked.values()])
            if [i["id"] for i in sample["items"]] != list(tracked):
                raise ValueError("tracked clip identity changed")
            current_project = manager.GetCurrentProject()
            if identity(current_project) != project_id or identity(current_project.GetCurrentTimeline()) != timeline_id:
                result["stopReason"] = "project-or-timeline-changed-during-snapshot"
                break
            sample["epochEndMs"] = clock.time() * 1000
            result["samples"].append(sample)
            elapsed = clock.monotonic() - start
            if elapsed >= duration_s:
                result["stopReason"] = "duration-limit"
                break
            clock.sleep(min(1 / rate_hz, duration_s - elapsed))
        if result["stopReason"] is None:
            result["stopReason"] = "sample-limit"
    except Exception as error:
        result["stopReason"] = "read-error: " + str(error)
    return result
