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


def read_lane_color_metadata(resolve, project_id, timeline_id):
    """Return the value, or None when the requested timeline cannot be read."""
    item = _timeline_item(resolve, project_id, timeline_id)
    return _read(item) if item else None


def replace_lane_color_metadata(resolve, project_id, timeline_id, expected, updated):
    """Compare and replace the owned key on the active, identified timeline."""
    if not isinstance(expected, str) or not isinstance(updated, str):
        return False
    if len(updated.encode("utf-8")) > MAX_BYTES:
        return False
    try:
        manifest = json.loads(updated)
    except (ValueError, RecursionError):
        return False
    if not isinstance(manifest, dict) or manifest.get("schema") != 1:
        return False
    if not isinstance(manifest.get("tracks"), dict):
        return False
    item = _timeline_item(resolve, project_id, timeline_id)
    if not item or _read(item) != expected:
        return False
    if expected == updated:
        return True
    return bool(item.SetThirdPartyMetadata({KEY: updated})) and _read(item) == updated
