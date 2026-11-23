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
        "sourceStartFrame": number(item.GetSourceStartFrame()),
        "sourceEndFrame": number(item.GetSourceEndFrame()),
        "trackIndex": number(track[1]), "audioVolumeDb": number(props.get("AudioVolume")),
        "audioVolumeEnabled": props.get("AudioVolumeEnabled"),
    }


def baseline_targets(timeline, selected, policy):
    """Bounded baseline target set; neighbors are candidates, not inferred edits."""
    tracked, roles = {}, {}

    def add(item, role):
        key = identity(item)
        tracked[key] = item
        roles.setdefault(key, [])
        if role not in roles[key]:
            roles[key].append(role)
        if len(tracked) > 32:
            raise ValueError("tracked clips exceed 32")

    for item in selected:
        add(item, "selected")
    if policy == "playhead-neighbors":
        item = timeline.GetCurrentVideoItem()
        if not item:
            raise ValueError("explicit playhead target unavailable")
        add(item, "playhead-video")
    for item in list(tracked.values()):
        linked = item.GetLinkedItems()
        if not isinstance(linked, list) or len(linked) > 32:
            raise ValueError("linked clip list unavailable or exceeds bound")
        for other in linked:
            add(other, "linked")
    if policy != "selected":
        tracks = {}
        for key, item in list(tracked.items()):
            track = item.GetTrackTypeAndIndex()
            if not isinstance(track, (list, tuple)) or len(track) != 2:
                raise ValueError("neighbor track unavailable")
            track = tuple(track)
            if track not in tracks:
                if len(tracks) >= 8:
                    raise ValueError("neighbor tracks exceed 8")
                values = timeline.GetItemListInTrack(*track)
                if not isinstance(values, list) or len(values) > 256:
                    raise ValueError("neighbor track unavailable or exceeds 256 items")
                positioned = [(number(i.GetStart(True)), number(i.GetEnd(True)), identity(i), i) for i in values]
                if any(start is None or end is None for start, end, _, _ in positioned):
                    raise ValueError("neighbor position unavailable")
                tracks[track] = sorted(positioned, key=lambda entry: entry[:3])
            ordered = tracks[track]
            matches = [index for index, entry in enumerate(ordered) if entry[2] == key]
            if len(matches) != 1:
                raise ValueError("baseline target missing or duplicated in neighbor track")
            index = matches[0]
            for other_index in (index - 1, index + 1):
                if 0 <= other_index < len(ordered):
                    add(ordered[other_index][3], "neighbor-candidate")
    return tracked, roles


def timeline_targets(timeline):
    """Fresh bounded inventory: split-created clips must not escape sampling."""
    counts = {kind: timeline.GetTrackCount(kind) for kind in ("video", "audio")}
    if any(type(n) is not int or n < 0 for n in counts.values()) or sum(counts.values()) > 16:
        raise ValueError("timeline tracks unavailable or exceed 16")
    tracked = {}
    for kind, count in counts.items():
        for index in range(1, count + 1):
            items = timeline.GetItemListInTrack(kind, index)
            if not isinstance(items, list) or len(items) > 256:
                raise ValueError("timeline track unavailable or exceeds 256 clips")
            for item in items:
                key = identity(item)
                if key in tracked:
                    raise ValueError("duplicate clip identity during timeline scan")
                tracked[key] = item
                if len(tracked) > 256:
                    raise ValueError("timeline clips exceed 256")
    return tracked


def sample_outcomes(resolve, trial, duration_s=30, rate_hz=4, *, target_policy="selected", clock=time):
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
    if target_policy not in ("selected", "selected-neighbors", "playhead-neighbors", "timeline-clips"):
        raise ValueError("unknown target policy")
    result = {"schema": "speed-editor-outcomes-v1", "trial": trial,
              "rateHz": rate_hz, "targetPolicy": target_policy, "samples": [], "stopReason": None,
              "limitations": ["non-atomic API snapshots", "explicit baseline targets only; neighbors are candidates",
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
        result["baselineSelectedIds"] = [identity(item) for item in selected]
        dynamic = target_policy == "timeline-clips"
        if dynamic:
            tracked = timeline_targets(timeline)
            roles = {key: ["timeline-candidate"] for key in tracked}
            result["limitations"][1] = "bounded timeline inventory per sample; new clips are candidates, not inferred native targets"
        else:
            tracked, roles = baseline_targets(timeline, selected, target_policy)
        previous_ids = set(tracked)
        result["baselineTrackedIds"] = list(tracked)
        result["trackedIds"] = list(tracked)
        result["targetRoles"] = roles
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
            if dynamic:
                tracked = timeline_targets(timeline)
                current_ids = set(tracked)
                sample["appearedIds"] = sorted(current_ids - previous_ids)
                sample["disappearedIds"] = sorted(previous_ids - current_ids)
                for key in tracked:
                    if key not in roles:
                        roles[key] = ["new-timeline-candidate"]
                if len(roles) > 512:
                    raise ValueError("observed clip identities exceed 512")
                result["trackedIds"] = list(roles)
                previous_ids = current_ids
            sample.update(page=resolve.GetCurrentPage(), playheadTimecode=timeline.GetCurrentTimecode(),
                          selectedIds=[identity(i) for i in current_selection],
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
