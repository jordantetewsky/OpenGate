// SPDX-License-Identifier: MIT
#pragma once
#include "keyboardlayerdraft.h"
#include "keyboarddoubletaptransfer.h"
#include "keyboardchordprofiles.h"

namespace Unbound {
// The panel's native editor may be recreated when the actual preset changes.
// Sidecar drafts and the copy buffer survive that presentation lifetime.
struct KeyboardLayerEditingState {
    KeyboardLayerEditingState(KeyboardDoubleTapProfiles &doubles,KeyboardHeldEditProfiles &holds,KeyboardChordProfiles *chords=nullptr):draft(doubles,holds),chordDraft(chords){}
    KeyboardLayerDraft draft;
    KeyboardDoubleTapTransfer transfer;
    KeyboardChordDraft chordDraft;
};
}
