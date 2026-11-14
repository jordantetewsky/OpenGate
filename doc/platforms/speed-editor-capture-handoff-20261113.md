# Active full-button capture handoff, November 13 late session

## Current user instruction

User ready to perform ordered 15-minute all-button capture, expects exact missing
button/gesture list when they say DONE. User selected Native profile, was on
Bluetooth, then connected USB. Most recent: **I quit Resolve. Install the correct
probe.** Do not ask permission again; finish corrected build/tests/atomic install.
Tell user when verified, then launch + arm and USB unplug/replug once. No capture
is running. Do not start the 15-minute timer before setup/explicit readiness.

## Worktree / checkpoint

/Users/jordantetewsky/Developer/OpenGate-features/keyboard-speed-editor-colors-20261112
branch feature/speed-editor-full-capture-20261113, current commit4aee086.
Accepted remap main checkpoint6a137e2, productionce2404c retained. Installed
4aee086 (old separate-HID probe) verified all25 files, loaded in Resolve PID21588
session0e150441-7dac-4848-a6b4-69bbac4ca71c before userquit.
Installed transaction38C9E0D0-6131-43B7-BDD1-2A18582EB651. stage
build/speed-editor-full-capture-20261113; installation-receipt.json updated.
Native profile confirmed in ~/Library/Application Support/Unbound/SpeedEditorProfiles.json.

## Real blocker and corrected design

Separate-process IOHID helper FAILED while Resolve running, even unsandboxed:
kIOReturnExclusiveAccess 0xe00002c5. Prior successful readiness was Resolve closed,
so cannot claim concurrent capture. Failure artifact:
~/Library/Logs/OpenGate/speed-editor-full-20261113-2318/readiness.jsonl.
Do NOT retry separate helper or claim readiness. Current native queue trace misses
some raw physical keys. No native start request was sent this launch.

Active agent /root/native_ownership now implementing corrected native capture:
- MacSpeedEditorReports module: allocation-free bounded raw recorder + original
  native callback forwarding. arm()/disarm(), drain()->vector<Event>, stats()
  fields registrations,callbacks,recorded,buttonDrops,dialDrops,oversize,copyFailures.
  Event ticks,thread,device,result,reportType,reportID,length,copied,bytes[128].
- SpeedEditorReportLease: exact Resolve GOT registration pointer lease, guard
  expected callsite/context/native callback, pin lifetime. acquire()/release()/pending().
- GOT0x11d293790 IOHIDDeviceRegisterInputReportCallback; nativecaller LR0x1009afb94;
  expected callback0x1009b7a84; contextnativeDevice+318 HID,+320 nativebuffer,size128;
  SpeedEditor vptr0x11d2e94e8, vendor/product existingguard.
- Replaces callback argument only when verified, keeps nativebuffer/context, calls
  original callback exactlyonce onallreports incl errors; onstop restores GOT only;
  alreadyregistered wrappers remain pinned/disarmed nativeforwarders untilnative
  unregister/disconnect. NO blind live callback re-registration, devicewrites or
  changing exclusive flag. User USB reconnect AFTER leaseacquire gives new guarded
  native registration. No preloader/startup timing reliance.

Parent owns integration into SpeedEditorInputProbe (src/platforms/macos): acquire
registrationlease before arm; disarm/release onstop; drain GUI raw reports to
existing nonrotating SpeedEditorTraceFile; decode via shared speededitorhidreports.h
only GUI; emit raw-ready/registration and first-report status, total/lossstats.
Then tests+build+atomic install, armrequest900pid/session whenuserready, ask USB
unplug/replug, verifyregisteredANDactualfirstpress, then GO fullchecklist.
Module responsibility rule still applies; coordinator only wires components.

Do NOT repeat DYLD startup approach: doc/platforms/macos.md records unsuccessful
DYLD_INSERT_LIBRARIES loading for Resolve (noenvironmententitlement). Native manager
calls Open1 beforematching thenOpen0 aftermatch with ignoredreturns; recorder-first
restart is unproven. Agent verifiedtheseaddresses; don'tchangeopenflags.

## Existing new code already committed / tests

4aee086 has nativeenqueue observation shared with remapping adapter; probe borrows
that tap instead of competing. 900-second duration, nativebuffer131072/dial98304;
nonrotating Qt SpeedEditorTraceFile; ordered47-step checklist includes43buttons.
All tests passed: native-events25, native-routing incl sharedtap, command-runtime,
input-probe (needs unsandboxed filewatcher), rawdecoder, universalO2build.
Currentnewagentfiles not yet integrated/built/installed.

## Install workflow

Copy previous stage scripts paths.txt, transaction.sh, rollback.command,
atomic-swap.py, install-atomic.sh,test-atomic-transaction.py into NEW stage.
Snapshot ACTUAL current installed25files into baseline/0,1,.. and hashes.
Snapshot actualsettings from ~/Library/Application Support/Unbound/{Workspace,
SpeedEditorProfiles,Arrangements}.json. Don't use CineWaltz path for user settings.
Copy prepare.py adaptpurpose. Commit clean before universalbuild:
env OPENGATE_INPUT_CUSTOMIZATION_PREVIEW=1 bash infrastructure/macos/build-widget-probe.sh
Then prepare.py, signature, transactiontemporaryfixture, atomicinstallosascript
administrator shell. Prioruserauthorization persists evenifResolveopen. Retain
oldinodes/rollback, verify25installedfiles and settingsunchanged, record receipt.
NeverkillResolve/userproject; theyalreadyquitnow. No push/mainmerge newprobe.

## Remaining live workflow

Nativeprofile + disposablepopulatedtimeline. Oncecorrectedbuildloaded, explicit
probe request ~/Library/Logs/OpenGate/speed-editor-input-trace.json needs pid/session,
operationstart,seconds900. Onecaptureperprocess. User reconnectsUSB AFTER armed.
First JOG/knownpress verifyrawcallback + nativeoutput thenfullchecklist:
doc/platforms/speed-editor-full-capture-checklist.txt.
Eachbutton single,double,hold2s,tap-thenhold2s,holdwheelL/R,1spause,5sgroupgaps.
FinalwheelJOG/SHTL/SCRL. OnDONE writestoprequest, ensurefinished + lossstatistics,
then report missingphysicalIDs/edges/gesturesequences; don'tlabelabsenceusererror.
Map rawIDs via native mapping evidence+orderedchecklist, don'tguessnames.

Read AGENTS.md and native-entry numberedcontract beforeinstallreview. Existing
workspaceentry/hotkey/Commands/flatPanels/bands/native-return unchanged; no new
workspace liveacceptanceclaimed. Audit links capture doc. Save concrete new
installation evidence and live missing-data results here before furtherhandoff.

## Corrected probe INSTALLED — latest authoritative checkpoint

Source e261f78ca0e24dd57c88eac71ccc31c3bb7b1385 built clean/universal O2.
Native report tests and integrated probe fixture pass. Atomic install/rollback
fixture passes. Actual corrected installation verifies all25files, strictsignature
and all3protectedsettings unchanged. Transaction /Library/Application Support/CineWaltz/OpenGate/Transactions/8E944A57-328C-41C7-AE5B-6B85C1CB16DE.
Stage build/speed-editor-connected-capture-20261113; installation-receipt.json.
No fullcapture/livehardware acceptance yet; recordingOFF. User quitResolve for
this install; next launch mustverifybuild e261f78, arm900secondprobe, then request
USB unplug/replug + firstknownpress before fullchecklist. Do notrunexternalHIDhelper.
Agent native_ownership is recovering all43rawID/name mapping read-only into
ignoredstage raw-button-map-evidence.json for eventualDONE missing-keyreport.

Resolve reopened by authorized open action. Actual loaded build e261f78,
PID22591, sessione37c536e-3258-43d6-bfaa-ca4458b53406. Installationreceiptupdated.
Asked user async toconfirm disposabletesttimelineopen; Nativeprofile retained.
Recorder stillOFF; nextstep AFTER userready armrequest thenUSBreconnect.

Raw-map investigation completed: ignored stage/raw-button-map-evidence.json
contains 106 exact native initializer entries. Only ten physical names are proven:
first six, ROLL11, SHTL28/JOG29/SCRL30. IMPORTANT: IDs1..43 are NOT established as
all43physicalcontrols; native table includes fullkeyboard/Replay extras and actual
SpeedEditor physical IDs may exceed43. Retain numeric unknownIDs and correlate
ordered livecapture/nativeevents; do not claim exactnamedmissingbuttons from a
fabricated contiguousID whitelist. Agent finished; no background work running.

## LIVE CAPTURE FINISHED — latest state

New session9598d306-43df-4630-9cd6-97b50fbaa66f PID23025 build e261f78.
Armed900s, replugUSB successful, JOGverified thenfulluserpass. Userchangedorder,
performed IN/OUTclear, saidDONE. Explicitstop completed/allthreeleasesrestored.
7650raw+17021native records; zeroerrors/drops/overflow,40distinctbuttonIDs with
balanceddown/up. AllnineCAM51..59 present. IN7+OUT8chord recorded. Missingexactly
TRANS34,SNAP46,SPLIT47 basednativehandlerproof from native_ownership agent.
RecordingOFF. Nextshorttestonlymissingthree requires freshResolve launch
(onecaptureperprocess), arming thenUSBreconnect asbefore. Do notretstuntilready.
Artifact build/speed-editor-connected-capture-20261113/capture-9598d306/{trace.jsonl,
active-session.json,coverage.json}. Receiptupdated scopedlivecaptureacceptance.
No broader remapping support, installation, push or mergeperformedaftercapture.
