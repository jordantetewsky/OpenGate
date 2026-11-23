import unittest
from native_trace import PREFIX, summarize_native_trace


def trace():
    def anchor(tick, wall):
        return {"ticks_before": str(tick), "ticks_after": str(tick), "unix_ms": wall}
    def snapshot(kind, transaction):
        return {"available": True, "uiOperationKind": kind, "transactionPresent": transaction}
    start = {"event": PREFIX + "started", "tick_numerator": 1, "tick_denominator": 1,
             "clock_sync": anchor(1_000_000_000, 1000)}
    raw = {"event": PREFIX + "raw-sample", "index": 0, "ticks": "2500000000",
           "decoded": [{"id": 3, "flags": 2, "units": 4096}]}
    begin = {"event": PREFIX + "operation-sample", "recordIndex": 0,
             "beginTicks": "2100000000", "endTicks": "2200000000",
             "stage": "detector-signal-window", "familyKind": 15,
             "windowComplete": True, "sameOwner": True,
             "before": snapshot(-1, False), "after": snapshot(15, True)}
    end = {"event": PREFIX + "operation-sample", "recordIndex": 1,
           "beginTicks": "4100000000", "endTicks": "4200000000",
           "stage": "consumer-selector-window", "selector": 306, "value": 19,
           "windowComplete": True, "sameOwner": True,
           "before": snapshot(15, True), "after": snapshot(-1, False)}
    finished = {"event": PREFIX + "finished", "raw_samples": 1, "samples": 0,
        "raw_button_drops": 0, "raw_dial_drops": 0, "raw_oversize": 0,
        "raw_copy_failures": 0, "raw_errors": 0, "dial_samples_dropped": 0, "overflow": False,
        "clock_sync": anchor(6_000_000_000, 6000),
        "native_operations": {"records": 2, "drained": 2, "drops": 0, "errors": 0, "pendingWindow": False}}
    stopped = {"event": PREFIX + "stopped", "clock_sync": anchor(6_000_000_000, 6000)}
    return [start, raw, begin, end, stopped, finished]


class NativeTraceTests(unittest.TestCase):
    def test_complete_capture_preserves_raw_units_and_window_evidence(self):
        result = summarize_native_trace(trace(), 2000, 5000)
        self.assertTrue(result["inputObserved"] and result["inputWindowBracketed"])
        self.assertTrue(result["operationStreamComplete"])
        self.assertEqual(result["wheelByFlags"]["2"]["signedUnits"], 4096)
        coverage = result["operationCoverage"][0]
        self.assertTrue(coverage["transactionOpeningObserved"] and coverage["transactionClearingObserved"])
        self.assertEqual(coverage["matchingEndWindows"], 1)
        self.assertIn("no proof", coverage["limitation"])

    def test_missing_index_and_loss_cannot_claim_completeness(self):
        rows = trace(); rows[1]["index"] = 1; rows[-1]["raw_dial_drops"] = 1
        result = summarize_native_trace(rows, 2000, 5000)
        self.assertFalse(result["inputSequenceContinuous"] or result["inputWindowBracketed"])
        rows = trace(); rows[3]["recordIndex"] = 7
        self.assertFalse(summarize_native_trace(rows, 2000, 5000)["operationStreamComplete"])

    def test_old_capture_is_not_given_an_invented_clock(self):
        rows = trace(); del rows[0]["clock_sync"]
        result = summarize_native_trace(rows, 2000, 5000)
        self.assertFalse(result["inputObserved"] or result["inputWindowBracketed"])
        self.assertTrue(any("retrospectively" in note for note in result["limitations"]))

    def test_wall_clock_jump_invalidates_alignment(self):
        rows = trace(); rows[-2]["clock_sync"]["unix_ms"] += 1000
        result = summarize_native_trace(rows, 2000, 5000)
        self.assertFalse(result["inputObserved"] or result["inputWindowBracketed"])

    def test_end_for_another_operation_is_not_a_matching_release(self):
        rows = trace(); rows[3]["value"] = 3
        coverage = summarize_native_trace(rows, 2000, 5000)["operationCoverage"][0]
        self.assertEqual(coverage["matchingEndWindows"], 0)
        self.assertEqual(coverage["otherEndValues"], [3])

    def test_lost_owner_or_exception_does_not_prove_transaction_cleared(self):
        for field in ("sameOwner", "windowComplete"):
            rows = trace(); rows[3][field] = False
            coverage = summarize_native_trace(rows, 2000, 5000)["operationCoverage"][0]
            self.assertFalse(coverage["transactionClearingObserved"])
            self.assertEqual(coverage["incompleteWindows"], 1)

    def test_capture_must_finish_and_contain_only_one_session(self):
        rows = trace()
        self.assertFalse(summarize_native_trace(rows[:-1], 2000, 5000)["inputObserved"])
        self.assertFalse(summarize_native_trace(rows + rows, 2000, 5000)["inputObserved"])

    def test_drain_completion_does_not_extend_recorded_interval(self):
        rows = trace(); rows[-1]["clock_sync"] = {"ticks_before": "9000000000", "ticks_after": "9000000000", "unix_ms": 9000}
        self.assertFalse(summarize_native_trace(rows, 2000, 7000)["inputWindowBracketed"])

    def test_close_up_alternate_branch_keeps_live_zoom_identity(self):
        rows = trace(); rows[2]["familyKind"] = 10; rows[2]["after"]["uiOperationKind"] = 16
        coverage = summarize_native_trace(rows, 2000, 5000)["operationCoverage"][0]
        self.assertEqual(coverage["operation"], "CLOSE UP / Live Zoom")


if __name__ == "__main__":
    unittest.main()
