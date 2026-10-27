"""Experimental API executor; native Undo/repaint acceptance remains unresolved."""
import json
import os
from audio_channel_plan import selected_audio_context, plan_audio_item


def cycle_selected_audio(resolve, direction, file_available=os.path.isfile, scope="all-source"):
    selected, video_count, _context, error = selected_audio_context(resolve, direction, scope)
    if error:
        return error
    results = []
    for item in selected:
        if item.GetTrackTypeAndIndex()[0] != "audio":
            continue
        entry = plan_audio_item(item, direction, file_available, scope)
        if entry["status"] == "ready":
            try:
                desired = {"track_mapping": entry["desired_mapping"]}
                if not item.SetSourceAudioChannelMapping(json.dumps(desired)):
                    entry.update(status="failed", reason="native-setter-rejected")
                elif json.loads(item.GetSourceAudioChannelMapping()).get("track_mapping") != desired["track_mapping"]:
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
