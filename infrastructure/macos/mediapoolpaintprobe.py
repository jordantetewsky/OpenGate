"""Disposable SDK probe for one canonical Media Pool source paint assignment."""

import json

KEY = "com.cinewaltz.opengate.media-pool-paint.v1"


def read_paint(item):
    raw = item.GetThirdPartyMetadata(KEY)
    if not isinstance(raw, str) or not raw or len(raw.encode("utf-8")) > 4096:
        return None
    try:
        record = json.loads(raw)
    except ValueError:
        return None
    if (isinstance(record, dict) and record.get("schema") == 1
            and record.get("scope") == "explicit-source" and isinstance(record.get("paint"), dict)
            and record.get("fallback") == item.GetClipColor()):
        return record
    return None


def apply_probe(scope, expected_source_id, serialized_paint, fallback):
    """Write an explicit selection on the caller-owned probe project and verify readback."""
    if not expected_source_id or not fallback or not isinstance(serialized_paint, dict):
        raise ValueError("Missing source identity, paint, or native fallback")
    record = {"schema": 1, "scope": "explicit-source", "paint": serialized_paint, "fallback": fallback}
    payload = json.dumps(record, separators=(",", ":"), ensure_ascii=False)
    if len(payload.encode("utf-8")) > 4096:
        raise ValueError("Paint exceeds the assignment record limit")
    scope.require_current()
    media = scope.project.GetMediaPool()
    selected = media.GetSelectedClips()
    if not isinstance(selected, list) or len(selected) != 1:
        raise RuntimeError("Select one owned source clip for the probe")
    item = selected[0]
    if item.GetUniqueId() != expected_source_id:
        raise RuntimeError("Selected source differs from the probe target")
    original_color = item.GetClipColor()
    original_metadata = item.GetThirdPartyMetadata()
    if not isinstance(original_metadata, dict) or KEY in original_metadata:
        raise RuntimeError("Probe requires readable metadata and an unused paint key")
    scope.require_current()
    if item.GetUniqueId() != expected_source_id:
        raise RuntimeError("Native source changed before assignment")
    try:
        if not item.SetClipColor(fallback) or item.GetClipColor() != fallback:
            raise RuntimeError("Native fallback was rejected")
        scope.require_current()
        if not item.SetThirdPartyMetadata({KEY: payload}) or read_paint(item) != record:
            raise RuntimeError("Exact source paint failed to read back")
        if item.GetThirdPartyMetadata() != {**original_metadata, KEY: payload}:
            raise RuntimeError("Source metadata readback changed unrelated keys")
    except Exception:
        scope.require_current()
        restored = item.SetClipColor(original_color) if original_color else item.ClearClipColor()
        if not restored or item.GetClipColor() != original_color or item.GetThirdPartyMetadata(KEY):
            raise RuntimeError("Probe could not restore the complete baseline; discard the owned test copy")
        raise
    return record


def verify_source_handoff(scope, archive, original_clip):
    """Exercise the guarded source carrier on the existing generated fixture."""
    from clipcolorroundtripprobe import inspect_import

    scope.require_current()
    manager = scope.manager
    pool = scope.project.GetMediaPool()
    media = original_clip.GetMediaPoolItem()
    if not media or not pool.SetSelectedClip(media):
        raise RuntimeError("Cannot select the generated source in the Media Pool")
    expected = {"timeline_id": scope.project.GetCurrentTimeline().GetUniqueId(),
                "id": original_clip.GetUniqueId(), "media_id": media.GetUniqueId(),
                "start": original_clip.GetStart(), "end": original_clip.GetEnd(),
                "duration": original_clip.GetDuration(), "source_fallback": "Green"}
    if not original_clip.SetClipColor("Orange"):
        raise RuntimeError("Cannot set the separate Timeline-instance control")
    paint = {"id": "source-paint-fixture", "name": "Source Paint Fixture", "category": "custom",
             "hex": "#83dbaf", "opacity": 100, "finish": "grain", "finishStrength": 45, "angle": 90,
             "stops": [{"id": "left", "hex": "#83dbaf", "position": 0, "opacity": 100},
                       {"id": "right", "hex": "#2c7761", "position": 100, "opacity": 100}]}
    record = apply_probe(scope, expected["media_id"], paint, expected["source_fallback"])
    payload = media.GetThirdPartyMetadata(KEY)
    identity = scope.identity
    scope.require_current()
    if original_clip.GetClipColor() != "Orange" or not scope.save() or not scope.close():
        raise RuntimeError("Source assignment altered the explicit Timeline color or could not be saved")
    scope.require_empty()
    scope.bind(manager.LoadProject(scope.name))
    timeline = scope.project.GetCurrentTimeline()
    clips = timeline.GetItemListInTrack("audio", 1)
    if scope.identity != identity or len(clips) != 1:
        raise RuntimeError("Cannot verify the original scratch project after reopening")
    clip = clips[0]
    if clip.GetClipColor() != "Orange" or read_paint(clip.GetMediaPoolItem()) != record:
        raise RuntimeError("Reopen failed to preserve the source paint and instance override")
    if not manager.ExportProject(scope.name, str(archive), False) or not scope.close():
        raise RuntimeError("Cannot export and close the owned project")
    imported = inspect_import(manager, archive, expected, KEY, payload,
                              allow_empty_placeholder=scope.allow_empty_placeholder)
    return {"source_paint_reopened": True, "source_paint_roundtrip": imported["source_paint_portable"],
            "native_undo_verified": False, "import": imported}
