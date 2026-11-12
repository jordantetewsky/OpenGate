// SPDX-License-Identifier: MIT
#pragma once
#include <QAbstractItemView>
#include <QAbstractProxyModel>
#include <QComboBox>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPointer>
#include <QSortFilterProxyModel>
#include <QSplitter>
#include <QShortcut>
#include <QTreeView>
#include <QVBoxLayout>
#include "diagnostics.h"
#include "devicecommandprojection.h"

namespace Unbound {
// Borrows the complete native command tree through separate read-only proxies.
// No invocation, source-model mutation, synthetic command rows or preset writes.
class NativeCommandBrowser : public QWidget {
public:
    explicit NativeCommandBrowser(QWidget *owner=nullptr,NativeCommandCatalog::Loader loader=NativeCommandIdentity::snapshot):QWidget(owner) {
        setObjectName("openGateDeviceCommandBrowser");
        catalog=new NativeCommandCatalog(this,std::move(loader));
        combined=new DeviceNativeCommandModel(this);
        auto layout=new QVBoxLayout(this);
        auto heading=new QHBoxLayout;
        auto title=new QLabel("Commands",this);heading->addWidget(title);heading->addStretch();
        filter=new QComboBox(this);filter->addItems({"Show All","Assigned","Unassigned"});
        filter->setObjectName("openGateDeviceCommandFilter");filter->setEnabled(false);
        heading->addWidget(filter);
        search=new QLineEdit(this);search->setPlaceholderText("Search");
        search->setObjectName("openGateDeviceCommandSearch");heading->addWidget(search);
        layout->addLayout(heading);
        auto splitter=new QSplitter(this);layout->addWidget(splitter,1);
        categoryView=new QTreeView(splitter);commandView=new QTreeView(splitter);
        categoryView->setObjectName("openGateDeviceCommandCategories");
        commandView->setObjectName("openGateDeviceCommands");
        categories=new DeviceCommandProjection(true,this,catalog);commands=new DeviceCommandProjection(false,this,catalog);
        categoryView->setModel(categories);commandView->setModel(commands);
        for(auto view:{categoryView,commandView}) {
            view->setEditTriggers(QAbstractItemView::NoEditTriggers);
            view->setAlternatingRowColors(true);view->setUniformRowHeights(true);
            view->setSelectionMode(QAbstractItemView::SingleSelection);
        }
        splitter->setStretchFactor(0,1);splitter->setStretchFactor(1,3);
        connect(search,&QLineEdit::textChanged,this,[this](const QString &text) {
            commandView->setRootIndex({});commands->setFilterFixedString(text);
            if(!text.isEmpty())commandView->expandAll();
        });
        connect(categoryView->selectionModel(),&QItemSelectionModel::currentChanged,this,[this](const QModelIndex &index) {
            search->clear();commandView->setRootIndex(commands->mapFromSource(categories->mapToSource(index)));
            commandView->expandToDepth(0);
        });
        connect(filter,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int index){
            commandView->setRootIndex({});commands->setAssignmentFilter(index);commandView->expandToDepth(0);
        });
        const auto accept=[this]{
            if(!choosing || selectedCommand().isEmpty())return;
            choosing=false;updatePrompt();if(assignRequested)assignRequested();
        };
        connect(commandView,&QTreeView::clicked,this,accept);
        connect(commandView,&QTreeView::activated,this,accept);
        auto cancel=new QShortcut(QKeySequence(Qt::Key_Escape),this);
        cancel->setContext(Qt::WidgetWithChildrenShortcut);
        connect(cancel,&QShortcut::activated,this,[this]{cancelChoosing();if(choiceCanceled)choiceCanceled();});
        unavailable=new QLabel("Open the native keyboard editor to load its command catalog.",this);
        unavailable->setWordWrap(true);unavailable->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        unavailable->setFixedHeight(fontMetrics().height()*3);
        layout->insertWidget(1,unavailable);
        // Catalog status changes do not resize the command area.
        auto policy=unavailable->sizePolicy();policy.setRetainSizeWhenHidden(true);unavailable->setSizePolicy(policy);
        catalogRefresh.setSingleShot(true);
        connect(&catalogRefresh,&QTimer::timeout,this,[this]{
            commands->catalogChanged();filter->setEnabled(catalog->available());
            if(!catalog->available())filter->setCurrentIndex(0);
            if(!catalog->available())choosing=false;
            updatePrompt();
            if(catalogChanged)catalogChanged();
        });
        catalog->changed=[this]{
            // Clear eligibility immediately, but never invalidate a proxy inside
            // the source model's begin/end row-removal or reset transaction.
            filter->setEnabled(catalog->available());
            catalogRefresh.start(0);
        };
    }
    ~NativeCommandBrowser() override {
        assignRequested={};catalogChanged={};choiceCanceled={};catalog->changed={};catalogRefresh.stop();
    }
    QString selectedCommand() const {return commands->commandIdentity(commandView->currentIndex());}
    void chooseFor(const QString &target,bool focusSearch=true) {
        choosing=catalog->available();destination=target;updatePrompt();
        if(choosing && focusSearch){search->setFocus(Qt::OtherFocusReason);search->selectAll();}
    }
    void cancelChoosing() {choosing=false;updatePrompt();}
    bool choosingCommand() const {return choosing;}
    bool revealCommand(const QString &id) {
        auto source=combined->mapFromSource(catalog->index(id));
        if(!source.isValid()) {
            const auto root=combined->index(combined->rowCount()-1,0);
            for(int row=0;row<combined->rowCount(root);++row) {
                const auto candidate=combined->index(row,0,root);if(combined->ownIdentity(candidate)==id){source=candidate;break;}
            }
        }
        if(!source.isValid())return false;
        search->clear();filter->setCurrentIndex(0);commandView->setRootIndex({});
        const auto index=commands->mapFromSource(source);if(!index.isValid())return false;
        for(auto parent=index.parent();parent.isValid();parent=parent.parent())commandView->expand(parent);
        commandView->setCurrentIndex(index);commandView->scrollTo(index,QAbstractItemView::PositionAtCenter);
        return true;
    }
    QList<NativeCommandIdentity::Context> contexts() const {return catalog->scopes();}
    NativeCommandIdentity::Context commandContext(const QString &id) const {return catalog->context(id);}
    bool assignmentAvailable() const {return catalog->available();}
    QString commandLabel(const QString &id) const {const auto own=combined->ownLabel(id);return own.isEmpty()?catalog->label(id):own;}
    void setProfile(const QJsonObject &profile) {commands->setProfile(profile);}
    std::function<void()> assignRequested,catalogChanged,choiceCanceled;
    bool bind(QWidget *nativeEditor) {
        QAbstractItemModel *source=nullptr;
        if(nativeEditor)for(auto view:nativeEditor->findChildren<QTreeView *>()) {
            auto model=view->model();
            if(!model || model->columnCount()<2)continue;
            bool commandsWidget=false;
            for(auto parent=view->parentWidget();parent && parent!=nativeEditor;parent=parent->parentWidget())
                if(QByteArray(parent->metaObject()->className())=="UiActionsEditorCommandsWidgetImp")commandsWidget=true;
            if(!commandsWidget)continue;
            while(auto proxy=qobject_cast<QAbstractProxyModel *>(model)) {
                if(!proxy->sourceModel())break;
                model=proxy->sourceModel();
            }
            if(source && source!=model){source=nullptr;break;}
            source=model;
        }
        bindModel(source);
        logEvent("keyboard.device.command-model",{{"bound",bool(source)},
            {"model_class",source?QString::fromLatin1(source->metaObject()->className()):QString()},
            {"root_rows",source?source->rowCount():0},{"source_writes",false},{"complete_catalog_verified",false}});
        if(!source)return false;
        return true;
    }
    // Same binding used after native discovery and by isolated model fixtures.
    void bindModel(QAbstractItemModel *source) {
        combined->setSourceModel(source);categories->setSourceModel(combined);commands->setSourceModel(combined);catalog->bind(source);
        search->setEnabled(source);
        if(!source)return;
        categoryView->expandToDepth(0);commandView->expandToDepth(0);
        for(int c=1;c<categories->columnCount();++c)categoryView->hideColumn(c);
        for(int c=2;c<commands->columnCount();++c)commandView->hideColumn(c);
        categoryView->header()->setSectionResizeMode(0,QHeaderView::Stretch);
        commandView->header()->setSectionResizeMode(0,QHeaderView::Stretch);
    }
private:
    bool choosing=false;
    QString destination;
    void updatePrompt() {
        unavailable->setText(!catalog->available()?"Command assignment is unavailable for this Resolve session.":
            choosing?"Choose a command for "+destination+". Click a command to fill the assignment; Esc cancels.":
            "Select an assignment to reveal its command. Choose a command to assign or replace it.");
        unavailable->setToolTip(catalog->available()?QString():catalog->status());
    }
    NativeCommandCatalog *catalog;
    DeviceNativeCommandModel *combined;
    QTimer catalogRefresh;
    QComboBox *filter;
    QLineEdit *search;
    QTreeView *categoryView,*commandView;
    DeviceCommandProjection *categories,*commands;
    QLabel *unavailable;
};
}
