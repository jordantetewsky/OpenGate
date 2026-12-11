"""Resolve workflow command identities for committed Color Manager swatches."""

import json
import re
from pathlib import Path


PREFIX = "clip-color.timeline.preset."
SCHEMAS = {"com.cinewaltz.opengate.palette-design.v1", "com.cinewaltz.opengate.palette-design.v2"}


def read_swatch_commands(palette_file, previous_manifest=None):
    if palette_file.stat().st_size > 256000:
        raise ValueError("Palette exceeds the Color Manager size limit")
    palette = json.loads(palette_file.read_text())
    if palette.get("schema") not in SCHEMAS or not isinstance(palette.get("presets"), list):
        raise ValueError("Expected a committed Color Manager palette")
    prior_labels = {}
    if previous_manifest:
        for row in json.loads(previous_manifest.read_text()):
            command = row["command"]
            if command.startswith(PREFIX):
                label = row["label"].removeprefix("OpenGate - ")
                if not label.startswith("Timeline Clip Color-") or not label.endswith(f"[{command.removeprefix(PREFIX)}]"):
                    raise ValueError("Invalid prior swatch workflow target")
                prior_labels[command] = label
    removed = palette.get("removedSwatches", {})
    if not isinstance(removed, dict):
        raise ValueError("Invalid removed swatch records")
    active_ids = {preset.get("id") for preset in palette["presets"]}
    retained = [{"id": identifier, "name": value.get("name")} for identifier, value in removed.items()
                if identifier not in active_ids and isinstance(value, dict)]
    results = {}
    for preset in palette["presets"] + retained:
        identifier, name = preset.get("id"), preset.get("name")
        if (not isinstance(identifier, str) or not re.fullmatch("[A-Za-z0-9_-]{1,100}", identifier)
                or identifier.startswith("native-") or not isinstance(name, str) or not 1 <= len(name.strip()) <= 80):
            raise ValueError("Invalid saved swatch identity or name")
        command = PREFIX + identifier
        if command in results:
            raise ValueError("Duplicate saved swatch ID")
        # Workflow filenames and native bindings can be coupled. Keep the prior
        # native identity, and report the current manager label independently.
        suffix = f" [{identifier}]"
        safe_name = re.sub(r"[\x00-\x1f<>:\"/\\|?*]", "-", name.strip())
        safe_name = safe_name.encode("utf-8")[:100].decode("utf-8", "ignore")
        label = prior_labels.get(command, f"Timeline Clip Color-{safe_name}{suffix}")
        if re.search(r"[\x00-\x1f<>:\"/\\|?*]", label):
            raise ValueError("Invalid swatch workflow filename")
        if len(("OpenGate - " + label + ".py").encode("utf-8")) > 255:
            raise ValueError("Swatch workflow filename exceeds the platform limit")
        results[command] = (label, name.strip())
    return results
