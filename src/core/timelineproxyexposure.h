// SPDX-License-Identifier: MIT
#pragma once
#include <QGraphicsProxyWidget>
#include <QGraphicsScene>
#include <QPointer>

namespace Unbound {
// Ask embedded native track views to render their exposed area. The Original
// and managed viewport can overlap during handoff, so the last lease restores
// only flags OpenGate changed.
class TimelineProxyExposure {
  public:
    TimelineProxyExposure() = default;
    Q_DISABLE_COPY(TimelineProxyExposure)
    ~TimelineProxyExposure() { reset(); }

    void apply(QGraphicsScene &scene) {
        for (int i = changed.size() - 1; i >= 0; --i)
            if (!changed.at(i)) changed.removeAt(i);
        for (auto item : scene.items()) {
            auto proxy = qgraphicsitem_cast<QGraphicsProxyWidget *>(item);
            if (!proxy || changed.contains(proxy)) continue;
            const int owners = proxy->property(leaseProperty).toInt();
            if (owners == 0 && proxy->flags().testFlag(QGraphicsItem::ItemUsesExtendedStyleOption))
                continue;
            changed.append(proxy);
            proxy->setProperty(leaseProperty, owners + 1);
            if (owners == 0) proxy->setFlag(QGraphicsItem::ItemUsesExtendedStyleOption, true);
        }
    }

    void reset() {
        for (const auto &proxy : changed) {
            if (!proxy) continue;
            const int owners = proxy->property(leaseProperty).toInt();
            if (owners > 1) {
                proxy->setProperty(leaseProperty, owners - 1);
            } else if (owners == 1) {
                proxy->setProperty(leaseProperty, {});
                proxy->setFlag(QGraphicsItem::ItemUsesExtendedStyleOption, false);
            }
        }
        changed.clear();
    }

  private:
    static constexpr const char *leaseProperty = "openGateTimelineProxyExposure";
    QVector<QPointer<QGraphicsProxyWidget>> changed;
};
} // namespace Unbound
