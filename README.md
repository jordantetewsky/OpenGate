# OpenGate

OpenGate by CineWaltz gives DaVinci Resolve movable panels, split/tab groups and
saved workspaces while preserving Resolve's real native content, as well as additional clip color paints, and track lane paints.

**CineWaltz OpenGate 0.0.3.5 Tester Preview**

- [Download for macOS (universal PKG)](https://github.com/jordantetewsky/OpenGate/releases/download/v0.0.3.5-f24a235/CineWaltz-OpenGate-0.0.3.5-macOS-universal.pkg)
- [Download for Windows (x64 EXE)](https://github.com/jordantetewsky/OpenGate/releases/download/v0.0.3.5-f24a235/CineWaltz-OpenGate-0.0.3.5-Windows-x64.exe)
- [Release notes and checksums](https://github.com/jordantetewsky/OpenGate/releases/tag/v0.0.3.5-f24a235)

## See OpenGate in action

When you first install and open Resolve with Opengate you should see a layout that looks like your default view with extra grab handles per panel:

<img width="700" alt="Screenshot 2026-10-26 at 3 34 57 AM" src="https://github.com/user-attachments/assets/c3a68115-2fb4-4f2c-a76e-a26b168026f8" />

It matches close to what you would natively see in Resolve.... You may notice this menu at the top- it includes two workspace presets, and one that is pinned to match something close to the native Resolve preset that allows you to always return to something familiar:

<img width="433" height="284" alt="Screenshot 2026-10-26 at 3 36 58 AM" src="https://github.com/user-attachments/assets/e6fe1587-47f1-440b-9bab-15b5b306c89f" />

You can grab and float windows, dock them magnetically etc.... You'll find that you get a freedom you never have experienced with the Resolve UI

<img width="1610" height="1280" alt="Screenshot 2026-12-17 at 9 12 29 AM" src="https://github.com/user-attachments/assets/d50d4368-89fe-4a13-9a20-b836263c256e" />

You'll also find additional commands, such as toggle maximum restore which allows you to temporarily maximize and restore any window, stabilize clip, and fixed playhead.

<img width="426" height="125" alt="Screenshot 2026-10-26 at 3 40 04 AM" src="https://github.com/user-attachments/assets/243cacdd-7897-4204-9433-5a7b9d13d3e7" />
<img width="431" height="47" alt="Screenshot 2026-10-26 at 3 40 16 AM" src="https://github.com/user-attachments/assets/8bf976b0-4ab7-456d-9f6a-496fea3554c6" />

It's great being able to temporarily maximize windows and go back to your workspace with a hotkey.

<img width="500" alt="Screenshot 2026-10-26 at 3 41 20 AM" src="https://github.com/user-attachments/assets/1c488919-b998-4620-a223-7c27366cec04" />

We've also added the ability to tint your track lanes and add custom clip paint colors using our color manager for organizational ease:

<img width="517" height="720" alt="clip color right click" src="https://github.com/user-attachments/assets/488a2f7e-818c-460e-befa-aba951dfa6d5" />

<img width="924" height="1019" alt="Screenshot 2026-12-16 at 8 58 06 PM" src="https://github.com/user-attachments/assets/c7fa8588-a9a9-49ae-9d7f-283fbf6c7474" />

<img width="1122" height="1166" alt="Screenshot 2026-12-16 at 8 58 29 PM" src="https://github.com/user-attachments/assets/e3dbba34-3003-4200-ad85-90e9dba2f928" />

<img width="2052" height="1113" alt="Screenshot 2026-12-16 at 8 57 27 PM" src="https://github.com/user-attachments/assets/1f7cc0eb-7784-4478-a498-3fffae96bb09" />

<img width="2042" height="1255" alt="Screenshot 2026-12-16 at 8 57 10 PM" src="https://github.com/user-attachments/assets/131dbf79-2de1-4ff1-8e3e-8d38e6a5f365" />


## Install and first launch

1. Download your platform's installer from the [0.0.3.5 release](https://github.com/jordantetewsky/OpenGate/releases/tag/v0.0.3.5-f24a235).
2. Save your work and quit Resolve, then double-click the `.pkg` (Mac) or `.exe` (Windows).
3. Open Resolve normally. OpenGate should load automatically. A first OpenGate
   profile opens **Resolve Layout**; existing profiles retain their last working
   arrangement, including unsaved changes and user presets.

Mac: universal Apple Silicon/Intel, macOS 15+, Resolve 21 at its standard location;
Developer ID signed and Apple notarized. Windows: x64, Resolve Studio 21.1 with
Qt 5.15.2; installer unsigned. Windows free-edition startup is unverified. Automatic
startup is implemented and fixture-tested; actual Windows Resolve plugin discovery
still needs tester confirmation. The Start-menu OpenGate launcher is for recovery.
Please report failures to load automatically.

Drag panel titles to rearrange, float or group them. Use **Panels** in the permanent
main title strip to hide and recall panels. **Workspace Toolbar** and **Page
Navigation** hide independently. **Use Original Resolve UI** restores native
ownership while preserving the OpenGate arrangement. The built-in Resolve Layout
is immutable; use **Save as New** for a writable preset.

Assign commands in Resolve's **Keyboard Customization → Workspace → Workflow
Integrations**. The hovered-panel command is **OpenGate - Maximize-Restore Hovered
Panel**. Physical/remapped keys and GPU rendering require live testing on Windows.

## Send support logs

Reproduce the issue, note its time, then double-click the export entry:

| Platform | Export entry | Raw log folder |
| --- | --- | --- |
| macOS | Applications → OpenGate Tools → Export OpenGate Support | `~/Library/Logs/OpenGate` |
| Windows | Start → OpenGate → Export OpenGate Support Logs | `%LOCALAPPDATA%\OpenGate\Logs` |

Send Jordan the **OpenGate support ZIP created on your Desktop**, plus your local
time/time zone, Resolve version and edition, OS version, page/panel, reproduction
steps, expected result and actual result. Include a screenshot for painting or
geometry issues; on Windows also include display scaling and monitor arrangement.
Nothing uploads automatically. Review the ZIP before sharing it.

Events identify OpenGate, module, build, session and sequence, along with observed
input/signals and operation outcomes. A recorded click is not proof that Resolve
completed an operation. Mac export filters private paths and project titles from
its event summary; Windows includes bounded logs and native widget inventories.
Neither exporter copies projects, media or databases. Mac prototype.3 logs stay
in `~/Library/Logs/Unbound`; prototype.4 export reads both folders.

## Uninstall and recovery

Quit Resolve, then use **Applications → OpenGate Tools → Uninstall OpenGate** on
Mac or **Start → OpenGate → Uninstall OpenGate** on Windows. Presets, shortcuts and
arrangements remain. Ordinary uninstall/reinstall does not create a fresh profile.
Keep a verified backup before any separately planned first-user demonstration.
Removing only the launcher does not remove the resident plugin.

## ROADMAP

Previews of what I'm building for the 0.0.3.6 release!

**Markers gain strokes, duration paints, text perviews and pinnable timeline marker boxes so you can read notes right on the timeline**
<img width="438" height="446" alt="Screenshot 2026-12-29 at 12 38 12 AM" src="https://github.com/user-attachments/assets/ef79fcec-027d-43d1-989f-c99cde7cee71" />

**Dockable Keyboard & Panel Editor**

<img width="2056" height="1263" alt="Screenshot 2026-12-21 at 3 42 37 AM" src="https://github.com/user-attachments/assets/621358cc-ca45-44a2-9f85-893f014feeda" />

**Double Tap Keymap Surface**

<img width="665" height="1106" alt="Screenshot 2026-12-21 at 6 18 52 AM" src="https://github.com/user-attachments/assets/d26229f3-6d36-4b80-a129-b8a7fc57c805" />

**Chords surface**

<img width="2684" height="2226" alt="chords" src="https://github.com/user-attachments/assets/cbab90f0-c84e-42f6-b2c1-53847743343b" />



## Verification and development

Read the [0.0.3 tester release and expected workflow](https://github.com/jordantetewsky/OpenGate/releases/tag/v0.0.3-prototype.1)
and the [checkpoint notes](doc/platforms/prototype003-v1-checkpoint.md).
Builds and fixtures do not establish installation or live acceptance. Jordan accepted
the tested Mac behavior as a checkpoint; broader native rendering and input testing
remains necessary on both platforms. Floating Source blink remains deferred polish;
docking target discovery remains under investigation. No performance improvement is claimed.
Prior releases remain available for recovery.

New cross-platform features require one behavioral specification, deliberate
shared-code/platform-adapter boundaries, equivalent coverage, Mac regressions,
and explicit platform gaps and live-test status. Two successful builds are not
cross-platform completion.

## Acknowledgments

OpenGate is developed by CineWaltz, based on
[Wolfgang Woehl's Unbound](https://github.com/wolfgangw/unbound). Inherited copyright
and MIT notices remain in [LICENSE](LICENSE). Internal Unbound identifiers remain
where needed for compatibility. See the [historical upstream README](doc/upstream-readme.md).
OpenGate is not affiliated with Blackmagic Design.


The opt-in keyboard/Speed Editor development preview now has an independent
profile editor (assignment rows, modifier layers, Save, Import/Export and draft recovery).
Command selection requires the guarded native catalog adapter; live acceptance
is pending. Hardware remapping remains disabled. See the
[implementation and acceptance plan](doc/platforms/opengate-input-customization-plan-20261111.md).
