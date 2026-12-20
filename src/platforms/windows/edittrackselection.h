// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/timelinecontentviewport.h"
#include "../../core/timelineeditlanerows.h"
#include "../../core/timelineeditlaneselection.h"
#include <QShortcut>
#ifdef Q_OS_WIN
#include "nativetimelineidentity.h"
#endif

namespace Unbound {
// Windows Edit header selection uses the native database UUID when available.
// Its session-only fallback is kept here and is never used to save lane colors.
class WindowsEditTrackSelection final : public QObject {
  public:
    explicit WindowsEditTrackSelection(QGraphicsView &timeline)
        : QObject(&timeline), view(&timeline) {
        setObjectName("openGateWindowsEditTrackSelection");
        refresh.setSingleShot(true);
        connect(&refresh, &QTimer::timeout, this, [this] { synchronize(); });
        view->installEventFilter(this);
        view->viewport()->installEventFilter(this);
        refresh.start(0);
    }

    ~WindowsEditTrackSelection() override {
        for (const auto &header : headers) delete header.selector.data();
    }

    LaneTrackSelection contextFor(QGraphicsObject *row) const {
        return selection.context(rowKeys.value(row));
    }

  protected:
    bool eventFilter(QObject *receiver, QEvent *event) override {
        switch (event->type()) {
        case QEvent::Show:
        case QEvent::Resize:
        case QEvent::ParentChange:
        case QEvent::LayoutRequest:
            refresh.start(0);
            break;
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonRelease:
            if (receiver == surface) observeBlank(*static_cast<QMouseEvent *>(event));
            break;
        default:
            break;
        }
        return false;
    }

  private:
    struct Header {
        QPointer<TimelineLaneSelectionButton> selector;
    };
    QPointer<QGraphicsView> view;
    QPointer<QWidget> surface;
    QPointer<QGraphicsScene> scene;
    QMetaObject::Connection sceneChanged;
    TimelineEditLaneSelection selection;
    QHash<QGraphicsObject *, QString> rowKeys;
    QHash<QGraphicsObject *, QString> sessionKeys;
    QHash<QString, Header> headers;
    QString timelineOwner;
    QTimer refresh;
    quint64 nextKey = 0;
    QRect blank;
    QRectF headerSceneBounds;
    std::optional<QPoint> blankPress;

    QString keyFor(QGraphicsObject *row) {
        auto session = sessionKeys.find(row);
        if (session == sessionKeys.end()) {
            session = sessionKeys.insert(row, QString::number(++nextKey));
            connect(row, &QObject::destroyed, this, [this, row] {
                rowKeys.remove(row);
                sessionKeys.remove(row);
                refresh.start(0);
            });
        }
        QString key;
#ifdef Q_OS_WIN
        key = WindowsNativeEditTrackIdentity::inspect(row, false).databaseId;
#endif
        if (key.isEmpty()) key = session.value();
        rowKeys.insert(row, key);
        return key;
    }

    void synchronize() {
        if (!view) return;
        const auto host = dynamic_cast<TimelineContentViewport *>(view->parentWidget());
        QWidget *nextSurface = host ? host->presentation() : view->viewport();
        if (surface != nextSurface) {
            if (surface) surface->removeEventFilter(this);
            for (const auto &header : headers) delete header.selector.data();
            headers.clear();
            surface = nextSurface;
            if (surface) surface->installEventFilter(this);
        }
        if (scene != view->scene()) {
            disconnect(sceneChanged);
            scene = view->scene();
            headerSceneBounds = {};
            timelineOwner.clear();
            if (scene) sceneChanged = connect(scene, &QGraphicsScene::changed, this,
                [this](const QList<QRectF> &damage) {
                    if (refresh.isActive()) return;
                    if (damage.isEmpty() || headerSceneBounds.isEmpty()) {
                        refresh.start(0);
                        return;
                    }
                    for (const auto &rect : damage)
                        if (rect.intersects(headerSceneBounds)) {
                            refresh.start(0);
                            return;
                        }
                });
            blankPress.reset();
        }
        if (!surface || !scene) return;

        QStringList order;
        const auto rows = TimelineEditLaneRows::trackOrder(*view);
#ifdef Q_OS_WIN
        for (const auto &row : rows) {
            const auto track = WindowsNativeEditTrackIdentity::inspect(row.header);
            if (!track.model) continue;
            const auto owner = WindowsNativeTimelineIdentity::inspect(track.model).mediaPoolItemId;
            if (!owner.isEmpty()) {
                if (!timelineOwner.isEmpty() && timelineOwner != owner) selection.clear();
                timelineOwner = owner;
            }
            break;
        }
#endif
        for (const auto &row : rows)
            if (row.header) order.append(keyFor(row.header));
        selection.sync(scene, order);

        auto layout = TimelineTrackHeaderLayout::discover(view);
        const QRect headerPixels(0, 0, qCeil(layout.nativeWidth), view->viewport()->height());
        headerSceneBounds = view->mapToScene(headerPixels).boundingRect();
        const QSet<QString> live(order.cbegin(), order.cend());
        if (!host) layout.configure(surface->size(), 0., 0., true);
        blank = host ? host->blankLaneHeaderSpace() : TimelineLaneHeaderSpace::blankHeaderSpace(layout, 1.);
        QSet<QString> visible;
        for (const auto &row : layout.nativeHeaderRows) {
            const auto key = rowKeys.value(row.header.data());
            if (key.isEmpty() || !live.contains(key)) continue;
            const auto bounds = host ? host->laneSelectionSpace(row.header)
                : TimelineLaneHeaderSpace::selectionSpace(layout, *view, row.header, 1.);
            if (bounds.isEmpty()) continue;
            visible.insert(key);
            auto &header = headers[key];
            if (!header.selector) addButton(header, key);
            if (header.selector->geometry() != bounds) header.selector->setGeometry(bounds);
            if (header.selector->isHidden()) header.selector->show();
        }
        for (auto it = headers.begin(); it != headers.end();) {
            if (visible.contains(it.key())) {
                ++it;
                continue;
            }
            if (it->selector) {
                it->selector->hide();
                it->selector->deleteLater();
            }
            it = headers.erase(it);
        }
        updateButtons();
    }

    void addButton(Header &header, const QString &key) {
        auto button = new TimelineLaneSelectionButton(surface);
        header.selector = button;
        connect(button, &QAbstractButton::clicked, this, [this, key, button] {
            selection.press(key, button->selectionModifiers());
            updateButtons();
        });
        button->setSweepHandler([this, key](QPoint global, auto phase) {
            using Phase = TimelineLaneSelectionButton::SweepPhase;
            if (phase == Phase::Begin) selection.beginSweep(key);
            selection.previewSweep(global, headers);
            if (phase == Phase::End) selection.endSweep();
        });
        auto escape = new QShortcut(QKeySequence(Qt::Key_Escape), button);
        escape->setContext(Qt::WidgetShortcut);
        connect(escape, &QShortcut::activated, this, [this] { clearSelection(); });
    }

    void observeBlank(const QMouseEvent &event) {
        if (event.button() != Qt::LeftButton) return;
        if (event.type() == QEvent::MouseButtonPress) {
            blankPress = blank.contains(event.pos()) ? std::optional<QPoint>{event.globalPos()}
                                                     : std::nullopt;
            return;
        }
        if (blankPress && blank.contains(event.pos()) &&
            (event.globalPos() - *blankPress).manhattanLength() < QApplication::startDragDistance())
            clearSelection();
        blankPress.reset();
    }

    void clearSelection() {
        selection.clear();
        updateButtons();
    }

    void updateButtons() {
        for (auto it = headers.cbegin(); it != headers.cend(); ++it)
            if (it->selector) it->selector->setChecked(selection.selected(it.key()));
    }
};

// Discover only the native Edit timeline, including a timeline restored from
// a floating host. No other Resolve drawing surface receives these controls.
class WindowsEditTrackSelectionDiscovery final : public QObject {
  public:
    explicit WindowsEditTrackSelectionDiscovery(QObject *owner) : QObject(owner) {
        qApp->installEventFilter(this);
        for (auto widget : QApplication::allWidgets()) discover(widget);
    }

  protected:
    bool eventFilter(QObject *object, QEvent *event) override {
        if (event->type() == QEvent::Show)
            if (auto widget = qobject_cast<QWidget *>(object)) discover(widget);
        return false;
    }

  private:
    static void discover(QWidget *widget) {
        auto view = qobject_cast<QGraphicsView *>(widget);
        if (!view || view->objectName() != "m_TiTimelineView" ||
            view->findChild<QObject *>("openGateWindowsEditTrackSelection", Qt::FindDirectChildrenOnly))
            return;
        new WindowsEditTrackSelection(*view);
    }
};
} // namespace Unbound
