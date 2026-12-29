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
#include <QSignalBlocker>
#include <QTreeView>
#include <QVBoxLayout>
#include "diagnostics.h"
#include "devicecommandprojection.h"
#include <QAction>
#include "nativecommandmodel.h"
#include "commandassignmentdelegate.h"
#include "commandsearchedit.h"

namespace Unbound {
// Borrows the complete native command tree through separate read-only proxies.
// Device-only commands are supplied by the caller. The borrowed source remains read-only.
class NativeCommandBrowser : public QWidget {
public:
    explicit NativeCommandBrowser(QWidget *owner=nullptr,NativeCommandCatalog::Loader loader=NativeCommandIdentity::snapshot,
                                  DeviceNativeCommandModel::DeviceCommands actions={}):QWidget(owner) {
        setObjectName("openGateDeviceCommandBrowser");setAutoFillBackground(true);
        catalog=new NativeCommandCatalog(this,std::move(loader));
        combined=new DeviceNativeCommandModel(this,std::move(actions));
        auto layout=new QVBoxLayout(this);
        auto heading=new QHBoxLayout;
        auto title=new QLabel("Commands",this);heading->addWidget(title);heading->addStretch();
        filter=new QComboBox(this);filter->addItems({"Show All","Assigned","Unassigned"});
        filter->setObjectName("openGateDeviceCommandFilter");filter->setEnabled(false);
        heading->addWidget(filter);
        search=new CommandSearchEdit(this);search->setPlaceholderText("Search");
        search->setObjectName("openGateDeviceCommandSearch");heading->addWidget(search);
        layout->addLayout(heading);
        auto *panes=new QHBoxLayout;panes->setSpacing(5);layout->addLayout(panes,1);
        categoryView=new QTreeView(this);commandView=new QTreeView(this);
        categoryView->setMinimumWidth(140);commandView->setMinimumWidth(220);
        categoryView->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Expanding);commandView->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Expanding);
        panes->addWidget(categoryView,1);panes->addWidget(commandView,3);
        categoryView->setObjectName("openGateDeviceCommandCategories");
        commandView->setObjectName("openGateDeviceCommands");
        categories=new DeviceCommandProjection(true,this,catalog);commands=new DeviceCommandProjection(false,this,catalog);
        categoryView->setModel(categories);commandView->setModel(commands);
        for(auto view:{categoryView,commandView}) {
            view->setEditTriggers(QAbstractItemView::NoEditTriggers);
            view->setAlternatingRowColors(true);view->setUniformRowHeights(true);
            view->setSelectionMode(QAbstractItemView::SingleSelection);
        }
        connect(search,&QLineEdit::textChanged,this,[this](const QString &text) {
            commandView->setRootIndex({});commands->setFilterFixedString(text);
            if(!text.isEmpty())commandView->expandAll();else commandView->expandToDepth(0);
            commandView->scrollToTop();
        });
        connect(categoryView->selectionModel(),&QItemSelectionModel::currentChanged,this,[this](const QModelIndex &index) {
            search->clear();commandView->setRootIndex(commands->mapFromSource(categories->mapToSource(index)));
            commandView->scrollToTop();
            commandView->expandToDepth(0);
        });
        connect(filter,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int index){
            commandView->setRootIndex({});commands->setAssignmentFilter(index);commandView->expandToDepth(0);
        });
        const auto accept=[this](const QModelIndex &index){
            if(index.column()!=0 || !choosing || selectedCommand().isEmpty())return;
            if(!catalog->available() && !combined->deviceCommand(selectedCommand()).isValid())return;
            choosing=false;updatePrompt();if(assignRequested)assignRequested();
        };
        connect(commandView,&QTreeView::clicked,this,accept);
        connect(commandView,&QTreeView::activated,this,accept);
        assignmentDelegate=new CommandAssignmentDelegate(commandView,[this](const QModelIndex &index,const QString &label){
            const auto id=commands->commandIdentity(index);if(!id.isEmpty() && removeAssignment)removeAssignment(id,label);
        });
        assignmentDelegate->canRemove=[this]{return bool(removeAssignment);};
        assignmentDelegate->canAdd=[this](const QModelIndex &index){return (choosing || bool(beginAssignment)) && !commands->commandIdentity(index).isEmpty();};
        assignmentDelegate->add=[this,accept](const QModelIndex &index){const auto command=index.sibling(index.row(),0);commandView->setCurrentIndex(command);if(!choosing && beginAssignment)beginAssignment(selectedCommand());else accept(command);};
        commandView->setItemDelegateForColumn(1,assignmentDelegate);
        auto cancel=new QShortcut(QKeySequence(Qt::Key_Escape),this);
        cancel->setContext(Qt::WidgetWithChildrenShortcut);
        connect(cancel,&QShortcut::activated,this,[this]{cancelChoosing();if(choiceCanceled)choiceCanceled();});
        unavailable=new QLabel("Open the native keyboard editor to load its command catalog.",this);
        unavailable->setWordWrap(true);unavailable->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        unavailable->setFixedHeight(fontMetrics().height()*2);
        layout->insertWidget(1,unavailable);
        // Catalog status changes do not resize the command area.
        auto policy=unavailable->sizePolicy();policy.setRetainSizeWhenHidden(true);unavailable->setSizePolicy(policy);
        catalogRefresh.setSingleShot(true);
        connect(&catalogRefresh,&QTimer::timeout,this,[this]{
            commands->catalogChanged();filter->setEnabled(catalog->available());
            if(!catalog->available())filter->setCurrentIndex(0);
            if(!assignmentAvailable())choosing=false;
            updatePrompt();
            if(catalogChanged)catalogChanged();
        });
        catalog->changed=[this]{
            // Clear eligibility immediately, but never invalidate a proxy inside
            // the source model's begin/end row-removal or reset transaction.
            filter->setEnabled(catalog->available());
            catalogRefresh.start(0);
        };
        if(combined->hasDeviceCommands())bindModel(nullptr);
    }
    ~NativeCommandBrowser() override {
        assignRequested={};catalogChanged={};choiceCanceled={};catalog->changed={};catalogRefresh.stop();
    }
    void showNotice(const QString &text){unavailable->setText(text);}
    void searchFor(const QString &text){search->setText(text);search->setFocus(Qt::OtherFocusReason);}
    QModelIndex nativeIndex(const QString &id) const{return catalog->index(id);}
    QString selectedCommand() const {return commands->commandIdentity(commandView->currentIndex());}
    void chooseFor(const QString &target,bool focusSearch=true) {
        choosing=assignmentAvailable();destination=target;updatePrompt();commandView->viewport()->update();
        if(choosing && focusSearch){search->setFocus(Qt::OtherFocusReason);search->selectAll();}
    }
    void cancelChoosing() {choosing=false;updatePrompt();commandView->viewport()->update();}
    void clearCommandSelection(){commandView->selectionModel()->clear();}
    bool choosingCommand() const {return choosing;}
    bool revealCommand(const QString &id) {
        auto source=combined->deviceCommand(id);
        if(!source.isValid())source=combined->preferredSource(catalog->index(id));
        if(!source.isValid() && combined->speedEditorRoot().isValid()) {
            const auto root=combined->speedEditorRoot();
            for(int row=0;row<combined->rowCount(root);++row) {
                const auto candidate=combined->index(row,0,root);if(combined->ownIdentity(candidate)==id){source=candidate;break;}
            }
        }
        if(!source.isValid())return false;
        auto index=commands->mapFromSource(source);
        const auto root=commandView->rootIndex();
        bool inRoot=!root.isValid();
        for(auto parent=index.parent();parent.isValid();parent=parent.parent())if(parent==root){inRoot=true;break;}
        if(!index.isValid() || !inRoot) {
            search->clear();filter->setCurrentIndex(0);commandView->setRootIndex({});
            index=commands->mapFromSource(source);
        }
        if(!index.isValid())return false;
        for(auto parent=index.parent();parent.isValid();parent=parent.parent())commandView->expand(parent);
        commandView->setCurrentIndex(index);commandView->scrollTo(index,QAbstractItemView::PositionAtCenter);
        return true;
    }
    QList<NativeCommandIdentity::Context> contexts() const {return catalog->scopes();}
    NativeCommandIdentity::Context commandContext(const QString &id) const {return catalog->context(id);}
    bool assignmentAvailable() const {return catalog->available() || combined->hasDeviceCommands();}
    NativeCommandIdentity::Command commandDescriptor(const QString &id) const {return catalog->command(id);}
    QString commandLabel(const QString &id) const {const auto own=combined->ownLabel(id);if(!own.isEmpty())return own;const auto source=combined->preferredSource(catalog->index(id));return source.isValid()?source.data().toString():catalog->label(id);}
    void setProfile(const QJsonObject &profile) {commands->setProfile(profile);}
    void setAssignments(QHash<QString,QStringList> labels){commands->setAssignments(std::move(labels));}
    void setRemoveAssignment(std::function<void(QString,QString)> remove) {removeAssignment=std::move(remove);}
    std::function<void()> assignRequested,catalogChanged,choiceCanceled;
    std::function<void(QString)> beginAssignment;
    bool bind(QWidget *nativeEditor) {
        auto source=nativeCommandModel(nativeEditor);
        bindModel(source);
        logEvent("keyboard.device.command-model",{{"bound",bool(source)},
            {"model_class",source?QString::fromLatin1(source->metaObject()->className()):QString()},
            {"root_rows",source?source->rowCount():0},{"source_writes",false},{"complete_catalog_verified",false}});
        if(!source)return false;
        return true;
    }
    // Same binding used after native discovery and by isolated model fixtures.
    void bindModel(QAbstractItemModel *source) {
        if(combined->sourceModel()==source && categories->sourceModel()==combined && commands->sourceModel()==combined)return;
        const QSignalBlocker categorySelection(categoryView->selectionModel());
        combined->setSourceModel(source);categories->setSourceModel(combined);commands->setSourceModel(combined);catalog->bind(source);
        search->setEnabled(source || combined->hasDeviceCommands());
        if(!search->isEnabled())return;
        categoryView->expandToDepth(0);commandView->expandToDepth(0);
        for(int c=1;c<categories->columnCount();++c)categoryView->hideColumn(c);
        for(int c=2;c<commands->columnCount();++c)commandView->hideColumn(c);
        categoryView->header()->setSectionResizeMode(0,QHeaderView::Stretch);
        // QTreeView stretches its last section by default, overriding the
        // delegate's size hint and hiding the remove button on long bindings.
        commandView->header()->setStretchLastSection(false);
        commandView->header()->setSectionResizeMode(0,QHeaderView::Stretch);
        commandView->header()->setSectionResizeMode(1,QHeaderView::ResizeToContents);
    }
private:
    bool choosing=false;
    CommandAssignmentDelegate *assignmentDelegate=nullptr;
    std::function<void(QString,QString)> removeAssignment;
    QString destination;
    void updatePrompt() {
        unavailable->setText(!assignmentAvailable()?"Command assignment is unavailable for this Resolve session.":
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
