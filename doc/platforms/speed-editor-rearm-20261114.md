# Reusable Speed Editor capture

Scope: collect missing TRANS 34, SNAP 46, SPLIT 47; reuse the existing native
forwarding callbacks for subsequent captures in the same Resolve process.

The shared capture epoch owns callback admission and in-flight accounting.
Native/raw recorders own their buffers; the raw ring is drained and reused,
not recreated. Leases retain exact-image guards and restoration; the old
process-lifetime claim flags are removed. The report stream resets decoded
pressed sets; trace files use session plus fresh capture UUID and exclusive
creation. The probe remains lifecycle coordination. Its hardware ownership
boundary allows the actual assembled request watcher flow to run in fixtures.
No duplicate profile state or parallel routing controller was added.

Verification:
- Native event forwarding: 25 checks passed, including concurrency, overflow,
  ABI forwarding and exception preservation.
- Native raw report and shared runtime routing fixtures: no failures.
- Input probe: 10,041 checks passed, including native-image rejection and actual
  directory watcher delivery (requires macOS access outside the sandbox).
- Re-arm: 32 checks passed: in-flight writer blocks re-arm; old and idle epochs
  rejected; a dial callback returning after re-arm cannot pollute the next run;
  actual watcher start/stop twice; independent counters, decoder state and files;
  same raw callback forwards exactly once during and between captures.

The new admission mechanism is OS-independent core used by both macOS recorders.
Windows has no native capture adapter; Windows compilation/live testing is not
claimed. Existing dispatch and workspace interfaces are untouched. Diff review:
callback admission moved from duplicated bool/counter code into the shared gate;
no old admission writers remain. Native addresses/code guards are unchanged.

First capture after launch still needs USB reconnection after arming to install
the native forwarding callback. Later captures reuse that callback while the
device remains connected. A fresh request_id permits repeating a timed-out
request. Each request must match current PID and diagnostic session. Maximum
capture duration stays 900 seconds. Nothing automatically arms at launch.

Installation and actual hardware re-arm verification pending at this commit.

Installed 23095dd after universal O2 build and strict signing verification.
All 25 managed files and three protected settings files verified. Temporary
install/rollback restored the preceding installation byte-for-byte.
Actual transaction: 5E466B7F-ECBB-4959-808B-DD3DB4FA1AB1.
Receipt: build/speed-editor-rearm-20261114/installation-receipt.json.
Helper SHA-256: ca22cb822357cb0605ab68a096d6275fb4a07f1705cde5c11279eea706df34b5.
Resolve was closed before installation; new runtime load and actual hardware
re-arm remain pending. No new capture is armed. No main merge or publication.

## Live missing-button capture and wheel regression

Loaded 23095dd in PID 5408, session 918896b4-d114-49da-8270-45ad8b32f7c4,
with Native profile selected. Capture 6abcded4-91f7-46a5-bff0-cc7c524536f3:
83 raw reports, 749 native observations, no drops/errors/overflow. TRANS 34
(9 down/up pairs), SPLIT 47 (17), SNAP 46 (7) captured with tap and hold
sequences; no unreleased keys. Existing first capture need not be repeated.

User reports wheel inactive after armed USB reconnection. Before reconnect,
native wheel events were observed; afterwards raw reports contain only one
zero-movement dial report and no nonzero wheel movement. Therefore held-wheel
coverage and transparent live dial behavior are NOT accepted. Explicit stop
restored all three leases without retained ownership. User confirmed jogwheel
working after the requested recorder-off USB reconnect and JOG test. This
narrows investigation to the capture/reconnect sequence but does not establish
causation. Recorder remains OFF. Same-process hardware re-arm not yet exercised.
Do not merge/promote this probe as accepted or repeat all button captures.

Immutable evidence: build/speed-editor-rearm-20261114/
capture-918896b4-d114-49da-8270-45ad8b32f7c4/{trace.jsonl,coverage.json}.
Trace SHA-256: 1717ec287d086d530b97be2c988b55a6b04e141ef02ad2dc56b3481b088248da.
