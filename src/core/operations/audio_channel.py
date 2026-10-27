"""Cycle selected timeline audio instances; never change Media Pool attributes.

Resolve supplies the API object. Importing this module performs no operation.
File availability is injected for tests; production uses the local filesystem.
"""
import json
import os


def _channel_change(raw, direction, scope="all-source", source_raw=None):
    mapping = json.loads(raw)
    count = mapping.get("embedded_audio_channels")
    tracks = mapping.get("track_mapping")
    if type(count) is not int or count < 1:
        return None, "no-embedded-audio"
    if mapping.get("linked_audio"):
        return None, "linked-source-mapping-unsupported"
    if not isinstance(tracks, dict) or len(tracks) != 1:
        return None, "multiple-output-mapping-unsupported"
    track = next(iter(tracks.values()))
    if not isinstance(track, dict) or str(track.get("type", "")).lower() != "mono":
        return None, "non-mono-mapping-unsupported"
    channels = track.get("channel_idx")
    if (not isinstance(channels, list) or len(channels) != 1
            or type(channels[0]) is not int or not 1 <= channels[0] <= count):
        return None, "unconnected-or-invalid-channel"
    if type(track.get("mute")) is not bool:
        return None, "invalid-mute-state"
    if count == 1:
        return None, "single-channel-source"
    eligible = list(range(1, count + 1))
    if scope == "skip-excluded":
        if not source_raw:
            return None, "source-configuration-unavailable"
        source = json.loads(source_raw)
        source_tracks = source.get("track_mapping")
        if (source.get("embedded_audio_channels") != count or source.get("linked_audio")
                or not isinstance(source_tracks, dict) or not source_tracks):
            return None, "source-configuration-unsupported"
        configured = set()
        for row in source_tracks.values():
            indices = row.get("channel_idx") if isinstance(row, dict) else None
            if (not isinstance(row, dict) or str(row.get("type", "")).lower() != "mono"
                    or not isinstance(indices, list) or len(indices) != 1
                    or type(indices[0]) is not int or not 0 <= indices[0] <= count):
                return None, "source-configuration-unsupported"
            if indices[0]:
                configured.add(indices[0])
        eligible = sorted(configured)
        if not eligible:
            return None, "no-configured-channels"
    before = channels[0]
    candidates = [c for c in eligible if c > before] if direction > 0 else [c for c in eligible if c < before]
    after = (candidates[0] if candidates else eligible[0]) if direction > 0 else (candidates[-1] if candidates else eligible[-1])
    if after == before:
        return None, "single-eligible-channel"
    track["channel_idx"] = [after]
    return ({"track_mapping": tracks}, before, after), None


def cycle_selected_audio(resolve, direction, file_available=os.path.isfile, scope="all-source"):
    """Snapshot selection per invocation and advance each eligible item once."""
    if type(direction) is not int or direction not in (-1, 1):
        return {"success": False, "reason": "invalid-direction"}
    if scope not in ("all-source", "skip-excluded"):
        return {"success": False, "reason": "invalid-channel-scope"}
    if resolve.GetCurrentPage() != "edit":
        return {"success": False, "reason": "edit-page-required"}
    manager = resolve.GetProjectManager()
    project = manager.GetCurrentProject() if manager else None
    timeline = project.GetCurrentTimeline() if project else None
    if timeline is None:
        return {"success": False, "reason": "no-current-timeline"}
    selected = list(timeline.GetSelectedClips() or [])
    results = []
    seen = set()
    video_count = 0
    for item in selected:
        track_type = item.GetTrackTypeAndIndex()[0]
        if track_type == "video":
            video_count += 1
        if track_type != "audio":
            continue
        identity = item.GetUniqueId()
        if not identity or identity in seen:
            return {"success": False, "reason": "ambiguous-audio-selection"}
        seen.add(identity)
    # Validate the complete identity set before any writes. Each selected audio
    # item then gets a fresh mapping immediately before its one native setter.
    for item in selected:
        if item.GetTrackTypeAndIndex()[0] != "audio":
            continue
        entry = {"status": "skipped"}
        try:
            media = item.GetMediaPoolItem()
            path = media.GetClipProperty("File Path") if media else None
            if not isinstance(path, str) or not path or not file_available(path):
                entry["reason"] = "source-file-unavailable"
            else:
                source_raw = media.GetAudioMapping() if scope == "skip-excluded" else None
                change, reason = _channel_change(item.GetSourceAudioChannelMapping(), direction, scope, source_raw)
                if reason:
                    entry["reason"] = reason
                else:
                    desired, before, after = change
                    entry.update(before=before, after=after)
                    if not item.SetSourceAudioChannelMapping(json.dumps(desired)):
                        entry.update(status="failed", reason="native-setter-rejected")
                    else:
                        actual = json.loads(item.GetSourceAudioChannelMapping())
                        if actual.get("track_mapping") != desired["track_mapping"]:
                            entry.update(status="failed", reason="mapping-readback-mismatch")
                        else:
                            entry["status"] = "changed"
        except Exception as error:
            entry.update(status="failed", reason="audio-mapping-error", error_type=type(error).__name__)
        results.append(entry)
    changed = sum(entry["status"] == "changed" for entry in results)
    failed = sum(entry["status"] == "failed" for entry in results)
    skipped = len(results) - changed - failed
    reasons = {}
    for entry in results:
        if entry.get("reason"):
            reasons[entry["reason"]] = reasons.get(entry["reason"], 0) + 1
    return {"success": changed > 0 and failed == 0, "changed": changed,
            "skipped": skipped, "failed": failed, "audio_selected": len(results),
            "video_selected": video_count, "reasons": reasons,
            "reason": "" if changed else ("no-selected-audio-clips" if not results else "no-clips-changed"),
            "channel_scope": scope, "method": "timeline-item-audio-mapping", "audible_result_verified": False}
