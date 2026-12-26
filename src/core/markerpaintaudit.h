// SPDX-License-Identifier: MIT
#pragma once
#include "diagnostics.h"
#include "markerpaintstore.h"
#include <QRegion>

namespace Unbound {
// Check only writes. A Qt paint event proves dispatch for the expected
// region, not that a particular pixel reached the display.
class MarkerPaintAudit {
public:
    explicit MarkerPaintAudit(QObject *owner):owner(owner) {}
    void request(const MarkerAnchor &anchor) {
        pending=anchor;
        expected={};
        QTimer::singleShot(350,owner,[this,token=++generation]{
            if(token==generation && pending)finish(expected.isEmpty()?"not-projected":"paint-not-dispatched");
        });
    }
    bool matches(const MarkerAnchor &anchor) const {
        return pending && pending->timeline==anchor.timeline && pending->key()==anchor.key();
    }
    void projected(const QRegion &region) {
        expected=region;
        if(expected.isEmpty())finish("native-or-hidden");
    }
    void painted(const QRegion &region) {
        if(pending && region.intersects(expected))finish("paint-dispatched");
    }
private:
    QObject *owner;
    quint64 generation=0;
    std::optional<MarkerAnchor> pending;
    QRegion expected;
    void finish(const QString &result) {
        logEvent("marker-color.render",{{"result",result},{"clip",!pending->clip.isEmpty()},
                                        {"frame",double(pending->frame)}});
        pending.reset();
        expected={};
    }
};
}
