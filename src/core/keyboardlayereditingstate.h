// SPDX-License-Identifier: MIT
#pragma once
#include "keyboardlayerdraft.h"
#include "keyboarddoubletaptransfer.h"

namespace Unbound {
// The panel's native editor may be recreated when the actual preset changes.
// Sidecar drafts and the copy buffer survive that presentation lifetime.
struct KeyboardLayerEditingState {
    KeyboardLayerEditingState(KeyboardDoubleTapProfiles &doubles,KeyboardHeldEditProfiles &holds):draft(doubles,holds){}
    KeyboardLayerDraft draft;
    KeyboardDoubleTapTransfer transfer;
};
}
