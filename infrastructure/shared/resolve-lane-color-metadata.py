# SPDX-License-Identifier: MIT
"""Transfer a Lane Color manifest through Resolve's timeline Media Pool item."""

import json


KEY = "com.cinewaltz.opengate.lane-color.v1"
MAX_BYTES = 256 * 1024


def _timeline_item(resolve, project_id, timeline_id):
    if not project_id or not timeline_id:
        return None
    project = resolve.GetProjectManager().GetCurrentProject()
    if not project or project.GetUniqueId() != project_id:
        return None
    timeline = project.GetCurrentTimeline()
    if not timeline or timeline.GetUniqueId() != timeline_id:
        return None
    return timeline.GetMediaPoolItem()


def _read(item):
    value = item.GetThirdPartyMetadata(KEY)
    # Resolve returns None or an empty string when this key has no value.
    return "" if value is None else value if isinstance(value, str) else None


def _manifest(value):
    if not isinstance(value, str) or len(value.encode("utf-8")) > MAX_BYTES:
        return None
    try:
        manifest = json.loads(value)
    except (ValueError, RecursionError):
        return None
    if not isinstance(manifest, dict) or manifest.get("schema") != 1:
        return None
    return manifest if isinstance(manifest.get("tracks"), dict) else None


def read_lane_color_metadata(resolve, project_id, timeline_id):
    """Return the value, or None when the requested timeline cannot be read."""
    item = _timeline_item(resolve, project_id, timeline_id)
    return _read(item) if item else None


def replace_lane_color_metadata(resolve, project_id, timeline_id, expected, updated):
    """Compare and replace the owned key on the active, identified timeline."""
    if not isinstance(expected, str) or not isinstance(updated, str):
        return False
    if _manifest(updated) is None:
        return False
    item = _timeline_item(resolve, project_id, timeline_id)
    if not item or _read(item) != expected:
        return False
    if expected == updated:
        return True
    return bool(item.SetThirdPartyMetadata({KEY: updated})) and _read(item) == updated


def copy_lane_color_to_duplicate(source, duplicate, remap):
    """Copy to a freshly duplicated Timeline using a verified track key map."""
    if not source or not duplicate or source.GetUniqueId() == duplicate.GetUniqueId():
        return False
    source_item, duplicate_item = source.GetMediaPoolItem(), duplicate.GetMediaPoolItem()
    if not source_item or not duplicate_item:
        return False
    value = _read(source_item)
    if value == "":
        return True
    manifest = _manifest(value)
    if manifest is None:
        return False
    source_tracks = manifest["tracks"]
    mapped = {}
    for old_key, paint in source_tracks.items():
        new_key = remap.get(old_key)
        if (not isinstance(new_key, str) or not new_key or len(new_key) > 128
                or new_key != new_key.strip() or new_key in mapped):
            return False
        mapped[new_key] = paint
    updated = json.dumps({**manifest, "tracks": mapped}, ensure_ascii=False, separators=(",", ":"))
    if len(updated.encode("utf-8")) > MAX_BYTES:
        return False
    existing = _read(duplicate_item)
    if existing == updated:
        return True
    if existing != "":
        return False
    return bool(duplicate_item.SetThirdPartyMetadata({KEY: updated})) and _read(duplicate_item) == updated
