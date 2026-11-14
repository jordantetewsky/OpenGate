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
