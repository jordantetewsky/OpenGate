// SPDX-License-Identifier: MIT
#pragma once
#include "../platform/nativecommandidentity.h"
#include "speededitorgesturepolicy.h"
#include "speededitornativesource.h"
#include <functional>
#include <optional>

namespace Unbound {
// Capability contract for original physical gestures after owned recognition.
// Platforms supply verified native effects; these identities are transient and
// never replace Native rows in a saved profile or become command catalog aliases.
struct SpeedEditorOriginalCommands {
    enum class Kind { Unavailable, NoAction, Command };
    struct Outcome {
        Kind kind=Kind::Unavailable;
        NativeCommandIdentity::Command command;
        bool doublePress=false;
        bool wheelRequiresHold=false;
        // Currently requests original JOG/notification preparation. Platforms
        // must admit a family explicitly; this does not authorize raw replay.
        bool sourceProtocol=false;
        // Platforms may supply live family policy (e.g. FULL VIEW). Omission
        // retains the original flags1/3 compatibility contract above.
        std::optional<SpeedEditorGesturePolicy> policy{};
        bool supported() const {return kind==Kind::NoAction || (kind==Kind::Command && !command.id.isEmpty());}
    };
    // Null source asks for static capability; a non-null source is the actual
    // physical press decision. valid=false never means verified no-action.
    using Resolver=std::function<Outcome(const QString &key,const QString &gesture,const SpeedEditorNativeSource *source)>;
};
}
