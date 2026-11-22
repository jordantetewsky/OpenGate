import unittest
from operations import summarize_operations


def event(kind, time, before="0x0", after="0x0", **extra):
    return {"kind": "operation-" + kind, "operationId": "move-1", "operation": "move",
            "epochMs": time, "owner": "0x1234", "ownerBefore": {"transaction": before},
            "ownerAfter": {"transaction": after}, "flags": [], **extra}


class OperationTests(unittest.TestCase):
    def test_whole_episode_is_retained_across_outcome_window(self):
        rows = [event("begin", 0), event("begin-return", 1, after="0x99"),
                event("update", 5), event("end-request", 8),
                event("cleanup", 10, before="0x99"), event("cleanup-return", 11, before="0x99")]
        result = summarize_operations(rows, 4, 6)[0]
        self.assertEqual(result["gaps"], [])
        self.assertTrue(result["transactionOpenedObserved"])
        self.assertTrue(result["transactionClearedObserved"])
        self.assertNotIn("safeToInvoke", result)
        self.assertNotIn("cancelled", result)
        self.assertEqual(summarize_operations(rows, 20, 30), [])

    def test_missing_begin_cleanup_and_destruction_remain_partial(self):
        rows = [event("update", 5, flags=["update-without-observed-begin"]),
                event("owner-destruction", 6)]
        result = summarize_operations(rows, 4, 7)[0]
        self.assertFalse(result["beginCallbackObserved"])
        self.assertFalse(result["transactionClearedObserved"])
        self.assertTrue(result["ownerDestructionObserved"])
        self.assertIn("update-without-observed-begin", result["flags"])
        self.assertIn("operation-end-request not observed", result["gaps"])

    def test_begin_callback_without_transaction_is_not_successful_start(self):
        rows = [event("begin", 0), event("begin-return", 1)]
        result = summarize_operations(rows, 0, 2)[0]
        self.assertTrue(result["beginCallbackObserved"])
        self.assertFalse(result["transactionOpenedObserved"])

    def test_end_return_can_show_clearing_without_generic_cleanup(self):
        rows = [event("end-request", 0, before="0x99"), event("end-request-return", 1, before="0x99")]
        result = summarize_operations(rows, 0, 2)[0]
        self.assertTrue(result["transactionClearedObserved"])
        self.assertFalse(result["cleanupReturned"])
        self.assertIn("operation-cleanup not observed", result["gaps"])

    def test_end_for_other_operation_is_not_matching_end(self):
        rows = [event("update", 0), event("end-request", 1, requestedOperation="audio-level")]
        result = summarize_operations(rows, 0, 2)[0]
        self.assertFalse(result["endRequestObserved"])
        self.assertEqual(result["endRequestsForOtherOperations"], ["audio-level"])
        self.assertIn("matching end request not observed", result["gaps"])


if __name__ == "__main__":
    unittest.main()
