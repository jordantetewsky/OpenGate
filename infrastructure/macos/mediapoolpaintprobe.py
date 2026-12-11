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
