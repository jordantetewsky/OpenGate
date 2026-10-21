# Interaction path audit

Compared source 091268b to installed dea9796. Read-only live logs, no process manipulation.
This is an implementation audit, not an end-to-end native/extension benchmark.

## Confirmed work and evidence

1. `panelcontrols.h::save` synchronously captures every panel/group, records page
   state, commits Workspace.json, compares the selected arrangement, rewires the
   workspace menu and schedules headers. Thus measured workspace.save spans are
   NOT disk-write timing alone. One expand trace spends about 140 ms in this path
   before window show; eight current invoke-to-expand/restore-log spans are
   242–810 ms, median408 ms. Final frame presentation is not measured.
2. `crashbreadcrumb.h::recordCrashBreadcrumb` reads/parses active-session.json,
   appends a bounded history and atomically rewrites the file synchronously for
   each matching ownership event. Retained current-build logs contain351 matching
   events, including repeated failures. Atomic writes preserve evidence but are
   not free. Duration and physical storage stalls are unmeasured.
3. `diagnosticsink.h` buffers bulk telemetry, but clicks, lifecycle requests and
   failures flush immediately on the GUI thread. This can also flush pending bulk
   records. File rotation additionally renames retained logs on the same thread.
   Keep crash evidence durable; do not simply discard all immediate logging.
4. `footerpanel.h::refresh` rediscovers native controls/actions, updates navigation
   copies and traverses QApplication::allWidgets to find a menu. Window resize,
   layout and show/hide events schedule it with40 ms coalescing. Header refresh
   also follows window layout events. Coalescing is not a fixed command delay,
   but each pass can add work and failed ownership transfers repeat.
5. `interactiondiagnostics.h` queues descendant-button scans after ChildAdded and
   ParentChange. On focused KeyPress, commandContext walks related top-level
   windows and their shortcut/action descendants. Window activation queues another
   action/button scan. These observers do not consume input but compete on the
   GUI thread. Key context scan already existed in091268b; dynamic scans are new.
6. `pagepanelinventory.h` captures up to2048 objects and their metaobject names,
   serializes JSON, commits and prunes files on the GUI thread after a750 ms
   scheduling delay. The750 ms is NOT spent sleeping and is NOT page-ready proof.
   Four initial Edit captures hit the2048 node cap. Fusion captures were558–572
   nodes in the initial visit. Move serialization/storage off GUI after safe
   collection, time-slice collection, or use explicitly armed diagnostic capture.
7. `panelsession.h::beginGroupedExpansion` creates a MacFloatingHost and transfers
   the leaf layout; restore transfers it back and deletes the host. Retaining a
   reusable host could avoid allocation/chrome setup, but cannot eliminate safe
   native ownership work by assertion. Validate lifetime, focus, native paint and
   page cleanup before changing this. The method is inherited from the baseline.
8. Scaling restores/reapplies widget metrics around grouped expansion ONLY when
   a non-default factor is active. At100%, refreshMetricScale exits via restore;
   no scale events were present in retained current logs. Not evidence for the
   user's100% latency. At other factors, attach calls scan/apply and then apply
   again; repeated metric writes/layout invalidations are a concrete optimization
   opportunity. Verify font inheritance and new-child scaling before changing it.
9. Edit page departure queues checkpoint -> restore expansion -> synchronous save
   before suspend. Entry calls restore/save through existing coordinator paths.
   A queued callback still blocks the GUI when executed. These need transaction
   boundaries and checkpoint timing, not arbitrary shorter timers.
10. Timeline was newly wrapped in QScrollArea by ac7f7ff. This changes geometry,
    scrolling and native-paint ancestry. It is an isolation candidate, not proven
    GPU/compositing overhead. Do not claim removing it fixes speed without a test.

## Paths that are not currently established causes

- Native preset files reload on file/directory notifications with100 ms debounce;
  they are not read for every key. Dispatch queues at0 ms, not a fixed100 ms wait.
- SurfaceReadiness queues readiness checks at0 ms. Its1000 ms timer is a failure
  deadline, not a normal wait. Do not shorten it to simulate optimization.
- Backdrop visibility alone has no isolated on/off timing. Do not blame the flag.
- Older logs have no matching maximize command trace; cannot compute old/new delta.
- General retained save medians: old156 ms(n162), new139.8 ms(n62), differing
  workloads. This identifies expensive persistence paths, not new-save regression.

## Correction order

1. Stable outer workspace header/center/footer topology; fix ownership failures.
2. Separate cheap dirty notification, complete state capture, persistence and menu
   refresh. Coalesce routine saves after interactions; explicit shutdown/page
   checkpoints must still preserve the last complete state and report failures.
3. Remove general diagnostic inventory from ordinary input/window activation;
   maintain targeted cached identities and bounded optional diagnostic capture.
4. Keep durable crash boundaries, reduce duplicate failure writes and move ordinary
   serialization/file I/O off the GUI thread with ordered bounded delivery.
5. Measure grouped-host reuse, nondefault scaling and Timeline wrapper separately.
6. Matched native-unloaded /091268b / corrected build tests, identical project,
   selection, arrangement and warmed/cold conditions; key dispatch and presented
   frame are distinct metrics. Native actions are not exact equivalents of every
   OpenGate feature, so label comparisons honestly. No release claim before live test.

Fusion discovery/adapters may continue on isolated branches using captured native
identities; shared layout/command regressions block integration acceptance, not
all Fusion development. No new runtime code installed by this audit.
