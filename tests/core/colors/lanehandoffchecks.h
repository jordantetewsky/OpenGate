// SPDX-License-Identifier: MIT
#pragma once
#include <cstdio>
#include "../../../src/core/lanecolormetadata.h"
#include "../../../src/core/lanecolortrackbindings.h"

namespace OpenGateTest {
inline bool laneHandoffKeepsTrackIdentity(const Unbound::ColorPreset &swatch) {
    using namespace Unbound;
    using LaneColorTrackBindings::Layout;
    using LaneColorTrackBindings::reconcile;
    const auto uuid = [](int n) { return QString("01234567-1234-4321-8899-%1").arg(n, 12, 10, QLatin1Char('0')); };
    const QString audio = "A/0/2";
    const Layout original{
        {uuid(1), audio, "", "dialogue", "A1"},
        {uuid(2), audio, "", "deleted", "A2"},
        {uuid(3), audio, "Effects", "effects", "A3"},
        {uuid(4), audio, "", "", "A4"},
        {uuid(5), audio, "", "", "A5"}
    };
    const auto tint = LaneColor{swatch, 47, "grain"}.json();
    const auto bus = QStringLiteral("fairlight-bus-7-0");
    const auto document = QJsonObject{{"schema", 1}, {"futureField", "preserved"},
        {"tracks", QJsonObject{{uuid(1), tint}, {uuid(2), tint}, {uuid(3), tint}, {uuid(4), tint}, {bus, tint}}}};
    const auto seeded = reconcile(document, original, "original");
    if (seeded["tracks"] != document["tracks"]) return false;

    // Native IDs remain authoritative when an edit changes track order.
    auto sameProject = original;
    sameProject.removeAt(1);
    sameProject.insert(1, {uuid(6), audio, "", "deleted", "A2"});
    if (reconcile(seeded, sameProject, "original")["tracks"] != document["tracks"]) return false;

    // Restore matching tracks after a stock import, even when the deleted
    // track's number is reused. Identical empty tracks remain unresolved.
    const Layout returned{
        {uuid(11), audio, "Effects", "effects", "A1"},
        {uuid(12), audio, "", "dialogue", "A2"},
        {uuid(13), audio, "", "different", "A3"},
        {uuid(14), audio, "", "", "A4"},
        {uuid(15), audio, "", "", "A5"}
    };
    const auto restored = reconcile(seeded, returned, "returned");
    const auto colors = restored["tracks"].toObject();
    if (colors.size() != 5 || colors[uuid(11)] != tint || colors[uuid(12)] != tint ||
        colors[uuid(2)] != tint || colors[uuid(4)] != tint ||
        colors[bus] != tint || colors.contains(uuid(13)) || restored["futureField"] != "preserved")
        return false;

    const Layout returnedAgain{
        {uuid(21), audio, "", "dialogue", "A1"},
        {uuid(22), audio, "Effects", "effects", "A2"},
        {uuid(23), audio, "", "deleted", "A3"},
        {uuid(24), audio, "", "", "A4"}
    };
    const auto again = reconcile(restored, returnedAgain, "returned-again")["tracks"].toObject();
    if (again[uuid(21)] != tint || again[uuid(22)] != tint || again.contains(uuid(23)) ||
        again.contains(uuid(24)) || again[uuid(2)] != tint || again[bus] != tint) return false;

    QByteArray bytes = QJsonDocument(restored).toJson(QJsonDocument::Compact);
    LaneColorMetadata metadata([&] { return std::optional<QByteArray>{bytes}; },
        [&](const QByteArray &expected, const QByteArray &next) {
            if (bytes != expected) return false;
            bytes = next;
            return true;
        }, [&] { return QSet<QString>{uuid(11), uuid(12), uuid(13), uuid(14), uuid(15)}; });
    const auto missing = metadata.unmatchedTints();
    if (missing.size() != 2) {
        std::fprintf(stderr, "Expected 2 unmatched tints, got %d, decoded %d\n",
                     int(missing.size()), bool(metadata.snapshot()));
        return false;
    }
    if (metadata.restoreUnmatched(uuid(4), uuid(11))) {
        std::fputs("Replaced an existing tint\n", stderr);
        return false;
    }
    if (!metadata.restoreUnmatched(uuid(4), uuid(14))) {
        std::fputs("Could not restore unmatched tint\n", stderr);
        return false;
    }
    const auto recovered = metadata.snapshot();
    return recovered && recovered->contains(uuid(14)) && !recovered->contains(uuid(4)) &&
        recovered->contains(uuid(2)) && metadata.unmatchedTints().size() == 1;
}
} // namespace OpenGateTest
