# December 11 additive color follow-up

The additive branch descends from the installed workspace build `5cbc889`.
`2b4f4f0` loaded normally with Input Customization and the existing workspace
routes enabled. The installer independently verified the 35 existing workflow
scripts and 146 preference files. The original **Working Build December 11**
archive and its restore transaction remain available.

The Color Manager and assignment fixtures verify the gradient-stop picker,
creating a swatch in the selected category and after the selected swatch,
cancelling creation without a placeholder, and reopening paint through an
Original Resolve viewport with a fixture document. The panel now gives available
height to the editor and offers a taller first floating window on a display that
can fit one. Color Manager and assignment fixtures passed. Native GPU display
after switching layout modes remains a live test.

The native document adapter can now attempt first assignment when the verified
native clip has no backing handle. It asks Resolve to set the fallback inside
the existing native history compound, verifies the created record and fallback,
then adds the metadata action to that same event. A clip with an unverified
identity cannot reach that transaction. There is no additional assignment or
history owner. Real multicam first assignment, Undo/Redo, save/reopen and the
same sequence on other clip types remain open.

Jordan confirmed the second DRP was opened and trimmed in stock Resolve on
another computer. Read-only comparison of both supplied exports found two
byte-identical custom paint payloads with unchanged stock fallback values,
attached to the respective video clip records after the owner IDs changed.
The range for **New Color** changed from start 829 and duration 224 to start
681 and duration 372. **New Gradient** retained start 1284 and duration 224.
Both clips reference ordinary video media. The original export has 2,662
video and 85 audio timeline items referencing multicam media with no serialized
backing record. This archive count describes saved state. It does not establish
what each item resolves to in a running session.

The earlier palette was prepared for an additive merge with the active test
swatches. Resolve was relaunched before the merge, so the personal palette was
left alone while it was running. No notification sound source was established
from the scoped macOS log check.
