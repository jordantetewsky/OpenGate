"""Offline native operation coverage; never interprets observations as an executor."""


def transaction_present(snapshot):
    value = (snapshot or {}).get("transaction")
    return isinstance(value, str) and value not in ("", "0x0")


def summarize_operations(events, start_ms, end_ms):
    episodes = {}
    included = set()
    for event in events:
        episode = event.get("operationId")
        if not episode or not event.get("kind", "").startswith("operation-"):
            continue
        episodes.setdefault(episode, []).append(event)
        timestamp = event.get("epochMs")
        if isinstance(timestamp, (int, float)) and start_ms <= timestamp <= end_ms:
            included.add(episode)
    summaries = []
    for episode, rows in episodes.items():
        if episode not in included:
            continue
        kinds = [row["kind"] for row in rows]
        begin_returns = [row for row in rows if row["kind"] == "operation-begin-return"]
        cleanup_returns = [row for row in rows if row["kind"] == "operation-cleanup-return"]
        end_returns = [row for row in rows if row["kind"] == "operation-end-request-return"]
        end_requests = [row for row in rows if row["kind"] == "operation-end-request"]
        matching_end = [row for row in end_requests if row.get("requestedOperation", row.get("operation")) == row.get("operation")]
        opened = any(not transaction_present(row.get("ownerBefore")) and
                     transaction_present(row.get("ownerAfter")) for row in begin_returns)
        cleared = any(transaction_present(row.get("ownerBefore")) and
                      row.get("ownerAfter", {}).get("transaction") == "0x0" for row in cleanup_returns + end_returns)
        gaps = []
        for kind in ("operation-begin", "operation-begin-return", "operation-update",
                     "operation-end-request", "operation-cleanup", "operation-cleanup-return"):
            if kind not in kinds:
                gaps.append(kind + " not observed")
        if not opened:
            gaps.append("transaction opening not established by snapshots")
        if not cleared:
            gaps.append("transaction clearing not established by snapshots")
        if end_requests and not matching_end:
            gaps.append("matching end request not observed")
        summaries.append({
            "operationId": episode, "operations": list(dict.fromkeys(r.get("operation") for r in rows)),
            "owners": list(dict.fromkeys(r.get("owner") for r in rows)),
            "beginCallbackObserved": "operation-begin" in kinds,
            "transactionOpenedObserved": opened,
            "updateCalls": kinds.count("operation-update"),
            "endRequestObserved": bool(matching_end),
            "endRequestsForOtherOperations": [row.get("requestedOperation") for row in end_requests if row not in matching_end],
            "cleanupReturned": bool(cleanup_returns), "transactionClearedObserved": cleared,
            "ownerDestructionObserved": "operation-owner-destruction" in kinds,
            "flags": list(dict.fromkeys(flag for row in rows for flag in row.get("flags", []))),
            "gaps": gaps,
            "scope": "whole captured episode intersecting outcome window",
            "limitation": "stage coverage only; cleanup is not proof of cancellation or safe external invocation",
        })
    return summaries
