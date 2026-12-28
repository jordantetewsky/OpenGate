// SPDX-License-Identifier: MIT
#include "keyboard-layer-fixture.h"
#include "../../../src/core/keyboardlayerattachment.h"
#include "../../../src/core/trackpadphysicswidget.h"
#include <QApplication>
#include <QStandardItemModel>
#include <QTemporaryDir>
#include <QMouseEvent>
#include <cassert>
#include <cstdio>
using namespace Unbound;

static void settle(){for(int i=0;i<8;++i)QApplication::processEvents();}
static QModelIndex find(QAbstractItemModel *model,const QString &label,const QModelIndex &parent={}){
    for(int row=0;row<model->rowCount(parent);++row){
        const auto index=model->index(row,0,parent);
        if(index.data().toString()==label)return index;
        const auto nested=find(model,label,index);if(nested.isValid())return nested;
    }
    return {};
}
static void choose(NativeCommandBrowser *browser,const QString &search,const QString &label){
    auto *field=browser->findChild<QLineEdit *>("openGateDeviceCommandSearch");
    auto *categories=browser->findChild<QTreeView *>("openGateDeviceCommandCategories");
    auto *results=browser->findChild<QTreeView *>("openGateDeviceCommands");
    assert(categories->width()>=140 && results->width()>=220 && results->isVisible());
    field->setText(search);settle();const auto index=find(results->model(),label);assert(index.isValid());
    assert(!find(results->model(),"Zoom Timeline In").isValid() || search=="zoom");
    for(auto parent=index.parent();parent.isValid();parent=parent.parent())results->expand(parent);
    results->scrollTo(index);settle();const auto pos=results->visualRect(index).center();assert(results->viewport()->rect().contains(pos));
    QMouseEvent press(QEvent::MouseButtonPress,pos,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QMouseEvent release(QEvent::MouseButtonRelease,pos,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    QApplication::sendEvent(results->viewport(),&press);QApplication::sendEvent(results->viewport(),&release);settle();
}
static void removeChip(QTreeView *view,const QModelIndex &command,const QString &label) {
    const auto chip=command.sibling(command.row(),1);assert(chip.data(DeviceCommandProjection::AssignmentLabelsRole).toStringList().contains(label));
    for(auto parent=chip.parent();parent.isValid();parent=parent.parent())view->expand(parent);
    view->scrollTo(chip);settle();const auto rect=view->visualRect(chip);
    const auto point=QPoint(qMin(rect.right()-34,rect.left()+view->fontMetrics().horizontalAdvance(label)+20),rect.center().y());
    if(!view->viewport()->rect().contains(point))
        std::fprintf(stderr,"assignment %s at %d,%d in %dx%d\n",qPrintable(label),point.x(),point.y(),
                     view->viewport()->width(),view->viewport()->height());
    assert(view->viewport()->rect().contains(point));
    QMouseEvent press(QEvent::MouseButtonPress,point,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QMouseEvent release(QEvent::MouseButtonRelease,point,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    QApplication::sendEvent(view->viewport(),&press);QApplication::sendEvent(view->viewport(),&release);settle();
}
int main(int argc,char **argv){
    QApplication app(argc,argv);QTemporaryDir temp;assert(temp.isValid());
    QStandardItemModel source;auto group=new QStandardItem("Edit");source.appendRow({group,new QStandardItem});
    const QStringList names{"Split Clips","Zoom Timeline In","OpenGate - Edit - Stabilize"};
    for(const auto &name:names)group->appendRow({new QStandardItem(name),new QStandardItem});
    const auto loader=[](QAbstractItemModel *model){
        NativeCommandIdentity::Snapshot result;auto parent=model->index(0,0);
        for(int row=0;row<model->rowCount(parent);++row){
            auto index=model->index(row,0,parent);const auto id=QString("fixture.%1").arg(row);
            result.ids[index]=id;result.commands[id]={id,id,{{},"Application"}};
        }
        return result;
    };
    auto prefs=std::make_shared<TrackpadPreferences>(temp.filePath("trackpad.json"));
    TrackpadPhysicsWidget trackpad(prefs,nullptr,nullptr,loader);trackpad.setAttribute(Qt::WA_DontShowOnScreen);trackpad.resize(1250,900);trackpad.show();settle();
    auto *browser=dynamic_cast<NativeCommandBrowser *>(trackpad.findChild<QWidget *>("openGateDeviceCommandBrowser"));
    assert(browser);browser->bindModel(&source);settle();
    trackpad.findChild<QPushButton *>("trackpadAssignment_down")->click();choose(browser,"split","Split Clips");
    auto *searchField=browser->findChild<QLineEdit *>("openGateDeviceCommandSearch");
    auto *clearSearch=searchField->findChild<QToolButton *>("openGateCommandClearSearch");
    assert(clearSearch && clearSearch->isVisible() && clearSearch->size()==QSize(18,18));
    clearSearch->click();settle();assert(searchField->text().isEmpty() && !clearSearch->isVisible());
    auto *save=trackpad.findChild<QPushButton *>("trackpadSave");assert(save->isEnabled() && prefs->value().bindings.isEmpty());
    save->click();assert(TrackpadGestureBindings::explicitBinding(prefs->value().bindings,3,"default","down")["id"]=="fixture.0");
    auto *trackpadFilter=browser->findChild<QComboBox *>("openGateDeviceCommandFilter");auto *trackpadResults=browser->findChild<QTreeView *>("openGateDeviceCommands");
    trackpadFilter->setCurrentIndex(1);settle();assert(find(trackpadResults->model(),"Split Clips").isValid());
    trackpadFilter->setCurrentIndex(2);settle();assert(!find(trackpadResults->model(),"Split Clips").isValid());
    trackpadFilter->setCurrentIndex(0);settle();
    removeChip(trackpadResults,find(trackpadResults->model(),"Split Clips"),"Application · 3 fingers · ↓");assert(save->isEnabled());save->click();
    assert(TrackpadGestureBindings::explicitBinding(prefs->value().bindings,3,"default","down")["type"]=="none");
    choose(browser,"split","Split Clips");save->click();
    trackpad.findChild<QPushButton *>("trackpadAssignment_left")->click();choose(browser,"drag","Drag Selected Clips");assert(save->isEnabled());save->click();
    assert(TrackpadGestureBindings::explicitBinding(prefs->value().bindings,3,"default","left")["type"]=="move-clips");
    trackpad.findChild<QPushButton *>("trackpadAssignment_clockwise")->click();choose(browser,"roll","Roll");assert(save->isEnabled());
    // The stand-alone widget has no host close callback. Use its explicit
    // discard action to return to the saved profile before testing layers.
    for(auto *button:trackpad.findChildren<QPushButton *>())if(button->text()=="Discard Changes")button->click();
    assert(!save->isEnabled());assert(TrackpadGestureBindings::explicitBinding(prefs->value().bindings,3,"default","clockwise").isEmpty());
    auto *shift=trackpad.findChild<QPushButton *>("trackpadModifier_shift");auto *option=trackpad.findChild<QPushButton *>("trackpadModifier_option");
    assert(shift && option);shift->click();option->click();assert(shift->isChecked() && option->isChecked());
    auto *up=trackpad.findChild<QPushButton *>("trackpadAssignment_up");up->click();assert(up->isChecked());choose(browser,"split","Split Clips");save->click();
    assert(TrackpadGestureBindings::explicitBinding(prefs->value().bindings,3,"shift+option","up")["id"]=="fixture.0");
    shift->click();assert(!shift->isChecked() && option->isChecked());option->click();assert(!option->isChecked());
    up->click();assert(!up->isChecked());choose(browser,"split","Split Clips");assert(!save->isEnabled());
    up->click();assert(up->isChecked());auto *pad=trackpad.findChild<QWidget *>("trackpadDirectionPad");
    QMouseEvent blank(QEvent::MouseButtonPress,QPoint(2,2),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);QApplication::sendEvent(pad,&blank);assert(!up->isChecked());
    auto *fingers=trackpad.findChild<QComboBox *>("trackpadAssignmentFingers");auto *context=trackpad.findChild<QComboBox *>("trackpadAssignmentContext");
    assert(fingers && context);fingers->setCurrentIndex(1);
    auto *counter=trackpad.findChild<QPushButton *>("trackpadAssignment_counterclockwise");counter->click();choose(browser,"audio level","Audio Level");save->click();
    assert(TrackpadGestureBindings::explicitBinding(prefs->value().bindings,4,"default","counterclockwise")["type"]=="audio-level");
    fingers->setCurrentIndex(0);shift->click();assert(context->isEnabled());context->setCurrentIndex(context->findData("selected"));
    auto *clockwise=trackpad.findChild<QPushButton *>("trackpadAssignment_clockwise");clockwise->click();choose(browser,"audio level","Audio Level");save->click();
    assert(TrackpadGestureBindings::explicitBinding(prefs->value().bindings,3,"shift+selected","clockwise")["type"]=="audio-level");
    // Explicit panel selection remains stable when selecting a direction.
    auto *table=trackpad.findChild<QTreeWidget *>("trackpadActiveGestureAssignments");assert(table);
    // A single clear must remove the effective timeline override as well as
    // the Application command without disturbing another movement.
    auto *clear=trackpad.findChild<QPushButton *>("trackpadClearGesture");
    assert(clear);
    auto *down=trackpad.findChild<QPushButton *>("trackpadAssignment_down");
    down->click();choose(browser,"audio level","Audio Level");save->click();
    table->setCurrentItem(table->topLevelItem(1));
    choose(browser,"split","Split Clips");save->click();
    table->setCurrentItem(table->topLevelItem(0));
    assert(TrackpadGestureBindings::resolve(prefs->value().bindings,3,"edit:timeline:shift+selected","down")["id"]=="fixture.0");
    assert(down->text().contains("Timeline") && down->text().contains(table->topLevelItem(1)->text(1)));
    clear->click();save->click();
    assert(TrackpadGestureBindings::resolve(prefs->value().bindings,3,"edit:timeline:shift+selected","down")["type"]=="none");
    assert(TrackpadGestureBindings::explicitBinding(prefs->value().bindings,3,"edit:timeline:shift+selected","down").isEmpty());
    assert(TrackpadGestureBindings::explicitBinding(prefs->value().bindings,3,"shift+selected","clockwise")["type"]=="audio-level");
    table->setCurrentItem(table->topLevelItem(1));up->click();choose(browser,"audio level","Audio Level");save->click();
    assert(TrackpadGestureBindings::explicitBinding(prefs->value().bindings,3,"edit:timeline:shift+selected","up")["type"]=="audio-level");
    up->click();table->setCurrentItem(table->topLevelItem(0));up->click();settle();
    assert(table->currentItem()==table->topLevelItem(0) && up->text().contains("Timeline · Audio Level"));
    table->setCurrentItem(table->topLevelItem(1));settle();
    assert(up->text().contains("Audio Level") && browser->selectedCommand()=="speed-editor.native.audio-level");
    assert(table->currentItem()->text(2)=="Timeline · ⇧ Shift · Any selected clips");
    auto *left=trackpad.findChild<QPushButton *>("trackpadAssignment_left");
    left->click();
    assert(table->currentItem()->text(2)=="Application · No modifier");
    table->itemDoubleClicked(table->currentItem(),2);
    assert(table->currentItem()==table->topLevelItem(0) && !shift->isChecked());
    assert(trackpad.findChild<QPushButton *>("trackpadModifier_none")->isChecked());
    auto *motionPreview=trackpad.findChild<QWidget *>("trackpadMotionPreview");
    auto *leftMovement=trackpad.findChild<QPushButton *>("trackpadAssignment_left");
    auto *rightMovement=trackpad.findChild<QPushButton *>("trackpadAssignment_right");
    assert(motionPreview && motionPreview->parentWidget()==pad);
    assert(motionPreview->geometry().center().x()>leftMovement->geometry().right() &&
           motionPreview->geometry().center().x()<rightMovement->geometry().left());
    assert(pad->mapTo(&trackpad,QPoint()).x()-shift->mapTo(&trackpad,QPoint(shift->width(),0)).x()>=12);
    if(const auto path=qEnvironmentVariable("OPENGATE_TRACKPAD_FLOW_SNAPSHOT");!path.isEmpty())assert(trackpad.grab().save(path));
    QDialog editor;editor.setAttribute(Qt::WA_DontShowOnScreen);editor.resize(1300,950);
    auto *keyboard=new UiKeyboardLayout(&editor);keyboard->setGeometry(0,0,1250,240);
    auto *preset=new QLabel("Editing",&editor);preset->setObjectName("lblPresetName");
    auto *presetDropdown=new QPushButton("⌄",&editor);presetDropdown->setObjectName("btnPresetSelectionButton");
    auto *info=new QWidget(&editor);info->setObjectName("frameKeyboardKeyInfo");info->setGeometry(0,250,450,650);
    auto *host=new UiActionsEditorCommandsWidgetImp(&editor);host->setGeometry(460,250,820,650);
    auto *view=new QTreeView(host);view->setModel(&source);
    auto *nativeField=new QLineEdit(host);nativeField->setText("split");
    KeyboardDoubleTapProfiles doubles(temp.filePath("doubles.json"));KeyboardHeldEditProfiles holds(temp.filePath("holds.json"));
    auto editing=std::make_shared<KeyboardLayerEditingState>(doubles,holds);
    editing->draft.entry("Editing").speedKey=QKeySequence(Qt::Key_Y);
    KeyboardLayerAttachment::install(&editor,doubles,holds,[]{return QString("Editing");},[]{},loader,editing);
    editor.show();
    keyboard->selectKey(Qt::Key_Y,0);
    auto *gestureAssignment=info->findChild<QLabel *>("openGateGestureSpeedAssignment");
    assert(gestureAssignment && gestureAssignment->isVisible());
    keyboard->selectKey(Qt::Key_Y,Qt::ShiftModifier);
    assert(!gestureAssignment->isVisible());
    editor.show();settle();auto *toggle=keyboard->findChild<QPushButton *>("openGateKeyboardDoubleTapSelector");assert(toggle && host->isVisible() && toggle->focusPolicy()==Qt::NoFocus);toggle->click();assert(toggle->isChecked());
    keyboard->selectKey(Qt::Key_R,0);settle();
    auto *keyBrowser=dynamic_cast<NativeCommandBrowser *>(editor.findChild<QWidget *>("openGateDeviceCommandBrowser"));assert(keyBrowser);
    assert(keyBrowser->findChild<QLineEdit *>("openGateDeviceCommandSearch")->text()=="split");
    choose(keyBrowser,"split","Split Clips");
    auto *keySave=editor.findChild<QPushButton *>("keyboardLayerSave");assert(keySave && keySave->isEnabled() && doubles.assignments("Editing").isEmpty());
    keySave->click();assert(doubles.assignments("Editing").size()==1);
    auto *keyResults=keyBrowser->findChild<QTreeView *>("openGateDeviceCommands");auto *keyFilter=keyBrowser->findChild<QComboBox *>("openGateDeviceCommandFilter");
    keyFilter->setCurrentIndex(1);settle();auto assigned=find(keyResults->model(),"Split Clips");assert(assigned.isValid());
    keyFilter->setCurrentIndex(2);settle();assert(!find(keyResults->model(),"Split Clips").isValid());
    keyFilter->setCurrentIndex(0);settle();assigned=find(keyResults->model(),"Split Clips");assert(assigned.isValid());
    removeChip(keyResults,assigned,"R");
    assert(keySave->isEnabled() && doubles.assignments("Editing").size()==1);keySave->click();assert(doubles.assignments("Editing").isEmpty());
    assert(keyBrowser->findChild<QLineEdit *>("openGateDeviceCommandSearch")->text()=="split");
    choose(keyBrowser,"split","Split Clips");keySave->click();assert(doubles.assignments("Editing").size()==1);
    preset->setText("Numberpad top");auto *layer=dynamic_cast<KeyboardGestureLayerWidget *>(info->findChild<QWidget *>("openGateKeyboardGestureLayer"));layer->refresh();
    assert(layer->selectedProfile()=="Numberpad top" && layer->doubleTapAssignments().isEmpty());
    toggle->click();assert(host->isVisible() && !keyBrowser->isVisible());toggle->click();keyboard->selectKey(Qt::Key_T,0);settle();choose(keyBrowser,"roll","Roll");assert(toggle->isChecked() && keySave->isEnabled());keySave->click();assert(holds.binding("Numberpad top",QKeySequence(Qt::Key_T)).operation==KeyboardHeldEditSession::Operation::Roll);
    assert(doubles.assignments("Editing").size()==1 && doubles.assignments("Numberpad top").isEmpty());
    toggle->click();
    assert(nativeField->text()==keyBrowser->findChild<QLineEdit *>("openGateDeviceCommandSearch")->text());
    // Regular keyboard: sibling native categories keep the actual native
    // command record and original persistent row while exposing its alias.
    QDialog nativeEditor;auto *nativeHost=new UiActionsEditorCommandsWidgetImp(&nativeEditor);
    QStandardItemModel nativeCommands,nativeCategories;
    nativeCommands.setColumnCount(2);
    auto *workspace=new QStandardItem("Workspace");nativeCommands.appendRow({workspace,new QStandardItem});
    auto *workflow=new QStandardItem("Workflow Integrations");workspace->appendRow({workflow,new QStandardItem});
    const QStringList nativeLabels{"OpenGate - Speed Editor - Roll (Hold + Jog)","OpenGate - Edit - Stabilize","OpenGate - Edit - Toggle Fixed Playhead",
        "OpenGate - Clip Color Selector","OpenGate - Show-Hide Mixer","OpenGate - Panel Content Scale-Reset",
        "OpenGate - Maximize-Restore Gesture Monitor","OpenGate - Load Keyboard Preset"};
    for(int i=0;i<nativeLabels.size();++i){
        auto *item=new QStandardItem(nativeLabels[i]);item->setData(QVariant::fromValue(qulonglong(i+1)),357);
        workflow->appendRow({item,new QStandardItem});
    }
    auto *openGate=new QStandardItem("OpenGate UI");openGate->setData("openGateUI",358);nativeCommands.appendRow({openGate,new QStandardItem});
    auto *application=new QStandardItem("Application");nativeCategories.appendRow(application);
    auto *navOpenGate=new QStandardItem("OpenGate UI");navOpenGate->setData("openGateUI",358);application->appendRow(navOpenGate);
    application->appendRow(new QStandardItem("Help"));
    auto *nativeResults=new QTreeView(nativeHost);nativeResults->setModel(&nativeCommands);
    auto *nativeNav=new QTreeView(nativeHost);nativeNav->setModel(&nativeCategories);
    const QPersistentModelIndex original(workflow->child(0)->index());
    auto *commandsLayout=new QVBoxLayout(nativeHost);
    auto *nativeSearch=new QLineEdit(nativeHost);
    commandsLayout->addWidget(nativeSearch);
    commandsLayout->addWidget(nativeNav);
    commandsLayout->addWidget(nativeResults);
    QTemporaryDir speedDir;
    GestureSpeedShortcut speedKeys(speedDir.filePath("speed.json"));
    KeyboardLayerDraft speedDraft(doubles,holds,speedKeys);
    bool edited=false;
    QString speedPreset="Gesture fixture";
    NativeKeyboardCommandCategories::install(nativeHost,&nativeEditor,&speedDraft,[&]{return speedPreset;},[&]{edited=true;});
    settle();
    auto speedGroup=find(&nativeCommands,"Speed Editor"),openGateGroup=find(&nativeCommands,"OpenGate Commands");
    auto speedNav=find(&nativeCategories,"Speed Editor"),openGateNav=find(&nativeCategories,"OpenGate Commands");
    assert(speedGroup.isValid() && openGateGroup.isValid() && speedGroup.row()==openGateGroup.row()+2);
    const auto panels=find(&nativeCommands,"OpenGate Panels");
    assert(panels.row()==openGateGroup.row()+1 && find(&nativeCategories,"OpenGate Panels").row()==openGateNav.row()+1);
    assert(find(&nativeCommands,"Clip Color Selector").parent()==openGateGroup);
    assert(find(&nativeCommands,"Load Keyboard Preset").parent()==openGateGroup);
    assert(find(&nativeCommands,"Show-Hide Mixer").parent()==panels);
    assert(find(&nativeCommands,"Panel Content Scale-Reset").parent()==panels);
    assert(find(&nativeCommands,"Maximize-Restore Gesture Monitor").parent()==panels);
    DeviceNativeCommandModel device;
    device.setSourceModel(&nativeCommands);
    const auto mixer=device.preferredSource(workflow->child(4)->index());
    const auto selector=device.preferredSource(workflow->child(3)->index());
    assert(mixer.parent().data()=="OpenGate Panels" && selector.parent().data()=="OpenGate Commands");
    assert(device.mapToSource(mixer)==workflow->child(4)->index() &&
           device.mapToSource(selector)==workflow->child(3)->index());
    assert(device.speedEditorRoot().data()=="Speed Editor");
    const auto cycle=find(&nativeCommands,"Cycle Gesture Speed");
    assert(cycle.parent()==openGateGroup && !cycle.data(357).isValid());
    nativeNav->setCurrentIndex(openGateNav);
    nativeEditor.resize(850,650);
    nativeHost->resize(850,650);
    nativeEditor.show();
    settle();
    const auto cell=cycle.sibling(cycle.row(),1);
    assert(!nativeResults->indexWidget(cell) && cell.data().toString().isEmpty());
    const auto assign=[&](int code) {
        nativeResults->expand(cycle.parent());
        nativeResults->scrollTo(cell);
        const auto point=nativeResults->visualRect(cell).center();
        QMouseEvent click(QEvent::MouseButtonPress,point,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
        QApplication::sendEvent(nativeResults->viewport(),&click);
        assert(cell.data()=="Press shortcut");
        QKeyEvent press(QEvent::KeyPress,code,Qt::NoModifier);
        QApplication::sendEvent(nativeResults,&press);
    };
    assign(Qt::Key_B);
    assert(cell.data()=="B");
    assign(Qt::Key_Escape);
    assert(cell.data()=="B");
    assign(Qt::Key_Backspace);
    assert(cell.data().toString().isEmpty());
    assign(Qt::Key_B);
    assert(edited && speedDraft.dirty(speedPreset) && speedDraft.entry(speedPreset).speedKey==QKeySequence(Qt::Key_B));
    nativeNav->setCurrentIndex(speedNav);
    assert(nativeResults->isRowHidden(cycle.row(),cycle.parent()));
    auto *allCommands=new QStandardItem("All Commands");
    nativeCategories.insertRow(0,allCommands);
    nativeNav->setCurrentIndex(allCommands->index());
    for(const auto &query:QStringList{"speed","gesture","cycle gesture speed","toggle"}) {
        nativeSearch->setText(query);
        assert(!nativeResults->isRowHidden(cycle.row(),cycle.parent()) && cell.data()=="B");
    }
    nativeSearch->setText("split");
    assert(nativeResults->isRowHidden(cycle.row(),cycle.parent()));
    nativeSearch->setText("opengate");
    assert(!nativeResults->isRowHidden(cycle.row(),cycle.parent()));
    assert(!nativeResults->isRowHidden(0,panels));
    assert(!nativeResults->isRowHidden(0,speedGroup));
    nativeSearch->clear();
    assert(!nativeResults->isRowHidden(cycle.row(),cycle.parent()));
    assert(speedDraft.save(speedPreset).isEmpty() && !speedDraft.dirty(speedPreset));
    GestureSpeedShortcut reopened(speedDir.filePath("speed.json"));
    assert(reopened.key(speedPreset)==QKeySequence(Qt::Key_B));
    nativeSearch->setText("gesture");
    assign(Qt::Key_C);
    assert(speedDraft.dirty(speedPreset));
    speedDraft.revert(speedPreset);
    nativeSearch->setText("speed");
    assert(cell.data()=="B");
    speedPreset="Second preset";
    nativeSearch->setText("gesture");
    assert(cell.data().toString().isEmpty());
    assign(Qt::Key_G);
    assert(speedDraft.save(speedPreset).isEmpty());
    GestureSpeedShortcut reloaded(speedDir.filePath("speed.json"));
    assert(reloaded.key("Gesture fixture")==QKeySequence(Qt::Key_B));
    assert(reloaded.key(speedPreset)==QKeySequence(Qt::Key_G));
    assert(speedNav.parent()==openGateNav.parent() && speedNav.row()==openGateNav.row()+2);
    assert(find(&nativeCommands,"Stabilize Clip").parent()==openGateGroup && find(&nativeCommands,"Fixed Playhead").parent()==openGateGroup);
    const auto rollAlias=find(&nativeCommands,"Roll (Hold + Jog)");
    assert(rollAlias.parent()==speedGroup && rollAlias.data(357)==original.data(357) && original.isValid());
    assert(nativeResults->isRowHidden(original.row(),original.parent()));
    nativeCommands.setData(original.sibling(original.row(),1),"R");
    assert(rollAlias.sibling(rollAlias.row(),1).data()=="R");
    NativeKeyboardCommandCategories::install(nativeHost,&nativeEditor);
    assert(nativeCommands.rowCount(speedGroup)==1);
    std::puts("PASS visible result panes, live Split/Drag/Roll search, trackpad Save/Cancel, Double Tap assignment and independent presets");
}
