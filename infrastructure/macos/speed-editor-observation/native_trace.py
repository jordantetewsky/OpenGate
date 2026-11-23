"""Read internal capture evidence without treating wheel units as edit results."""
import math

PREFIX = "speed-editor.input-trace."
FAMILIES = {4: ("ROLL", 3), 10: ("CLOSE UP / Change Y Position", 10),
            11: ("AUDIO LEVEL", 13), 15: ("MOVE", 19), 16: ("CLOSE UP / Live Zoom", 10)}


def is_native_trace(rows):
    return isinstance(rows, list) and any(isinstance(row, dict) and
        row.get("event") == PREFIX + "started" for row in rows)


def _anchor(row, scale):
    try:
        value = row["clock_sync"]
        first, last = int(value["ticks_before"]), int(value["ticks_after"])
        wall = float(value["unix_ms"])
        if first < 0 or last < first or not math.isfinite(wall):
            return None
        return ((first + last) / 2, wall, (last - first) * scale / 2 + 1)
    except (KeyError, TypeError, ValueError, OverflowError):
        return None


def _continuous(rows, count, field="index"):
    return isinstance(count, int) and len(rows) == count and all(
        row.get(field) == index for index, row in enumerate(rows))


def _coverage(rows):
    groups = {}
    for row in rows:
        before, after = row.get("before", {}), row.get("after", {})
        kind = row.get("familyKind")
        if kind == 10 and after.get("uiOperationKind") == 16:
            kind = 16  # CLOSE UP's alternate native branch is Live Zoom.
        if kind not in FAMILIES:
            kind = before.get("uiOperationKind") if before.get("uiOperationKind") in FAMILIES else after.get("uiOperationKind")
        if kind not in FAMILIES:
            continue
        name, held = FAMILIES[kind]
        group = groups.setdefault(kind, {"operation": name, "uiOperationKind": kind,
            "observedWindows": 0, "incompleteWindows": 0, "updateWindows": 0,
            "matchingEndWindows": 0, "otherEndValues": [],
            "transactionOpeningObserved": False, "transactionClearingObserved": False})
        group["observedWindows"] += 1
        complete = row.get("windowComplete") is True and row.get("sameOwner") is True and \
            before.get("available") is True and after.get("available") is True
        if not complete:
            group["incompleteWindows"] += 1
            continue
        group["transactionOpeningObserved"] |= before.get("transactionPresent") is False and after.get("transactionPresent") is True and after.get("uiOperationKind") == kind
        group["transactionClearingObserved"] |= before.get("transactionPresent") is True and after.get("transactionPresent") is False and before.get("uiOperationKind") == kind
        if row.get("stage") == "consumer-selector-window":
            group["updateWindows"] += row.get("selector") == 307
            if row.get("selector") == 306:
                if row.get("value") == held:
                    group["matchingEndWindows"] += 1
                else:
                    group["otherEndValues"].append(row.get("value"))
    for group in groups.values():
        group["limitation"] = "Observed callback windows only; no proof of commit, cancellation, edit success or safe external invocation."
    return list(groups.values())


def summarize_native_trace(rows, lo, hi):
    """Summarize one capture against an API wall-clock window, failing explicitly.

    Old internal traces lack clock anchors and remain unaligned. Never assign
    synthetic consecutive sequence numbers to make incomplete data look complete.
    """
    grouped = {}
    for row in rows:
        if isinstance(row, dict):
            grouped.setdefault(row.get("event"), []).append(row)
    starts, ends = grouped.get(PREFIX + "started", []), grouped.get(PREFIX + "finished", [])
    stops = grouped.get(PREFIX + "stopped", [])
    result = {"inputSource": "internal-native-trace", "inputObserved": False,
        "inputSequenceContinuous": False, "inputWindowBracketed": False,
        "wheelByFlags": {}, "buttonReports": [], "operationCoverage": [], "limitations": []}
    if len(starts) != 1 or len(stops) != 1 or len(ends) != 1:
        result["limitations"].append("exactly one started, stopped and finished capture is required")
        return result
    start, end = starts[0], ends[0]
    raw = grouped.get(PREFIX + "raw-sample", [])
    native = grouped.get(PREFIX + "sample", [])
    operations = grouped.get(PREFIX + "operation-sample", [])
    raw_complete = _continuous(raw, end.get("raw_samples")) and _continuous(native, end.get("samples"))
    loss_fields = ("raw_button_drops", "raw_dial_drops", "raw_oversize", "raw_copy_failures",
                   "raw_errors", "dial_samples_dropped", "overflow")
    raw_complete &= all(end.get(field) == 0 for field in loss_fields)
    operation_stats = end.get("native_operations", {})
    result["operationStreamComplete"] = bool(operation_stats and
        _continuous(operations, operation_stats.get("records"), "recordIndex") and
        operation_stats.get("drained") == len(operations) and
        operation_stats.get("drops") == 0 and operation_stats.get("errors") == 0 and
        operation_stats.get("pendingWindow") is False)
    result["inputSequenceContinuous"] = raw_complete
    if not raw_complete:
        result["limitations"].append("input counts, indices or loss counters do not establish a complete stream")
    if not result["operationStreamComplete"]:
        result["limitations"].append("native operation stream is absent, incomplete or reports coverage errors")
    result["cleanupBlocked"] = bool(grouped.get(PREFIX + "cleanup-blocked"))
    if result["cleanupBlocked"]:
        result["limitations"].append("capture reports incomplete lease cleanup")
    try:
        scale = float(start["tick_numerator"]) / float(start["tick_denominator"]) / 1_000_000
        if not math.isfinite(scale) or scale <= 0:
            raise ValueError()
    except (KeyError, TypeError, ValueError, ZeroDivisionError, OverflowError):
        result["limitations"].append("native clock timebase is unavailable")
        return result
    # Draining can finish after input admission closes. The stop anchor, not the
    # later file-finalization time, bounds the interval actually being recorded.
    first, last = _anchor(start, scale), _anchor(stops[0], scale)
    if not first or not last or last[0] < first[0]:
        result["limitations"].append("paired native/wall clock anchors are unavailable; old traces cannot be aligned retrospectively")
        return result
    drift = abs((last[1] - first[1]) - (last[0] - first[0]) * scale)
    uncertainty = max(first[2], last[2]) + drift
    result["clockDriftMs"] = drift
    result["clockUncertaintyMs"] = uncertainty
    if drift > first[2] + last[2] + 5:
        result["limitations"].append("wall clock changed relative to native time; outcome alignment is unverified")
        return result
    result["inputWindowBracketed"] = raw_complete and first[1] + uncertainty <= lo <= hi <= last[1] - uncertainty
    if not result["inputWindowBracketed"]:
        result["limitations"].append("complete input capture does not conservatively bracket the outcome window")

    def timestamp(row, field="ticks"):
        try:
            return first[1] + (int(row[field]) - first[0]) * scale
        except (KeyError, TypeError, ValueError, OverflowError):
            return None

    for row in raw:
        time = timestamp(row)
        if time is None or not lo <= time <= hi:
            continue
        result["inputObserved"] = True
        for packet in row.get("decoded", []):
            if packet.get("id") == 4:
                result["buttonReports"].append({"epochMs": time, "decoded": packet})
            elif packet.get("id") == 3:
                units = packet.get("units")
                if not isinstance(units, (int, float)) or not math.isfinite(units):
                    continue
                key = str(packet.get("flags"))
                group = result["wheelByFlags"].setdefault(key, {"packets": 0, "signedUnits": 0,
                    "absoluteUnits": 0, "positivePackets": 0, "negativePackets": 0})
                group["packets"] += 1
                group["signedUnits"] += units
                group["absoluteUnits"] += abs(units)
                group["positivePackets"] += units > 0
                group["negativePackets"] += units < 0
    aligned = []
    for row in operations:
        end_ms = timestamp(row, "endTicks")
        begin_ms = timestamp(row, "beginTicks")
        if begin_ms is not None and end_ms is not None and begin_ms <= hi and end_ms >= lo:
            aligned.append(row)
    result["operationCoverage"] = _coverage(aligned)
    result["limitations"].append("Clock-aligned observation windows are correlations, not atomic clip snapshots or a wheel-to-frame/dB conversion.")
    return result
