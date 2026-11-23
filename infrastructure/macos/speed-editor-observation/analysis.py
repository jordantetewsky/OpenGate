"""Offline comparison of measured clip outcomes and retained native input.

No Resolve access. Endpoint deltas remain separate from wheel units; this module
does not fit or invent a universal frames/dB/trackpad conversion.
"""
import json
import sys
from operations import summarize_operations
from native_trace import is_native_trace, summarize_native_trace


def records(value):
    if isinstance(value, dict):
        if value.get("probe") == "speed-editor-input-v1":
            yield value
        else:
            for child in value.values():
                yield from records(child)
    elif isinstance(value, list):
        for child in value:
            yield from records(child)


def difference(before, after, field):
    a, b = before.get(field), after.get(field)
    return b - a if isinstance(a, (int, float)) and isinstance(b, (int, float)) else None


def analyze(outcomes, input_data):
    if outcomes.get("schema") != "speed-editor-outcomes-v1":
        raise ValueError("unknown outcome schema")
    samples = outcomes.get("samples", [])
    result = {"trial": outcomes.get("trial"), "sampleCount": len(samples),
              "outcomeStop": outcomes.get("stopReason"), "clips": [],
              "limitations": list(outcomes.get("limitations", [])), "inputObserved": False}
    if len(samples) < 2:
        result["limitations"].append("insufficient outcome samples")
        return result
    first, last = samples[0], samples[-1]
    result["windowEpochMs"] = [first["epochEndMs"], last["epochStartMs"]]
    base = {item["id"]: item for item in first["items"]}
    for item in last["items"]:
        if item["id"] not in base:
            continue
        original = base[item["id"]]
        same_track_type = original["trackType"] == item["trackType"]
        result["clips"].append({"id": item["id"],
            "startDeltaFrames": difference(original, item, "startFrame"),
            "endDeltaFrames": difference(original, item, "endFrame"),
            "sourceStartDeltaFrames": difference(original, item, "sourceStartFrame"),
            "sourceEndDeltaFrames": difference(original, item, "sourceEndFrame"),
            "targetRoles": outcomes.get("targetRoles", {}).get(item["id"], []),
            "audioDeltaDb": difference(original, item, "audioVolumeDb"),
            "trackDelta": difference(original, item, "trackIndex") if same_track_type else None,
            "trackTypeBefore": original["trackType"], "trackTypeAfter": item["trackType"],
            "audioEnabledBefore": original.get("audioVolumeEnabled"),
            "audioEnabledAfter": item.get("audioVolumeEnabled")})
    result["selectionChanged"] = any(s["selectedIds"] != first["selectedIds"] for s in samples)
    result["pages"] = list(dict.fromkeys(s["page"] for s in samples))
    result["maxSnapshotSpanMs"] = max(s["epochEndMs"] - s["epochStartMs"] for s in samples)
    result["maxSampleGapMs"] = max(b["epochStartMs"] - a["epochEndMs"] for a, b in zip(samples, samples[1:]))
    if is_native_trace(input_data):
        internal = summarize_native_trace(input_data, *result["windowEpochMs"])
        result["limitations"].extend(internal.pop("limitations"))
        result.update(internal)
        return finish_analysis(result)
    event_list = list(records(input_data))
    result["inputStops"] = [e for e in event_list if e.get("kind") == "stopped"]
    lo, hi = result["windowEpochMs"]
    result["operationCoverage"] = summarize_operations(event_list, lo, hi)
    armed = [e for e in event_list if e.get("kind") == "armed"]
    starts = [e.get("epochMs") for e in armed if isinstance(e.get("epochMs"), (int, float))]
    stops = [e.get("epochMs") for e in result["inputStops"] if isinstance(e.get("epochMs"), (int, float))]
    sequences = [e.get("sequence") for e in event_list]
    result["inputSequenceContinuous"] = bool(sequences and all(
        isinstance(a, int) and isinstance(b, int) and b == a + 1 for a, b in zip(sequences, sequences[1:])))
    result["inputWindowBracketed"] = bool(len(starts) == 1 and len(stops) == 1 and
        starts[0] <= lo and stops[0] >= hi and result["inputSequenceContinuous"])
    if not result["inputWindowBracketed"]:
        result["limitations"].append("input session does not bracket the outcome window; completeness unverified")
    if any(e.get("truncated") or e.get("cleanupErrors") for e in result["inputStops"]):
        result["limitations"].append("input stopped with truncation or cleanup errors; inspect stop records")
    # Keep flags distinct: absolute shuttle and relative jog packets are not
    # interchangeable. Sum is only a raw report summary, never frame distance.
    wheels = {}
    result["buttonReports"] = []
    for event in event_list:
        timestamp = event.get("epochMs")
        if event.get("kind") != "report" or not isinstance(timestamp, (int, float)) or not lo <= timestamp <= hi:
            continue
        result["inputObserved"] = True
        for report in event.get("reports", []):
            if report.get("id") == 4:
                result["buttonReports"].append({"epochMs": timestamp, "keys": report.get("keys", [])})
            elif report.get("id") == 3:
                flag = str(report["flags"])
                group = wheels.setdefault(flag, {"packets": 0, "signedUnits": 0, "absoluteUnits": 0,
                                                 "positivePackets": 0, "negativePackets": 0})
                units = report["units"]
                group["packets"] += 1
                group["signedUnits"] += units
                group["absoluteUnits"] += abs(units)
                group["positivePackets"] += units > 0
                group["negativePackets"] += units < 0
    result["wheelByFlags"] = wheels
    if not result["inputObserved"]:
        result["limitations"].append("no matching timestamped input; outcome deltas alone do not establish wheel response")
    return finish_analysis(result)


def finish_analysis(result):
    if result["selectionChanged"] or len(result["pages"]) > 1:
        result["limitations"].append("selection/page changed; do not use this trial as a fixed-context calibration")
    result["limitations"].append("endpoint correlation only; inspect original samples for reversals, snapping, clipping, or delayed commit")
    return result


if __name__ == "__main__":
    with open(sys.argv[1]) as stream:
        outcomes = json.load(stream)
    with open(sys.argv[2]) as stream:
        text = stream.read()
        try:
            inputs = json.loads(text)
        except json.JSONDecodeError:
            inputs = [json.loads(line) for line in text.splitlines() if line.strip()]
    print(json.dumps(analyze(outcomes, inputs), indent=2))
