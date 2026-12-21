// SPDX-License-Identifier: MIT
#include "../../../src/core/keyboardcustomizationheader.h"
#include <QApplication>
#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <cassert>
#include <cstdio>

int main(int argc,char **argv) {
    QApplication app(argc,argv);QDialog editor;editor.setAttribute(Qt::WA_DontShowOnScreen);
    auto *layout=new QVBoxLayout(&editor);auto *header=new QWidget(&editor);header->setObjectName("frameTopToolBar");
    auto *headerLayout=new QHBoxLayout(header);auto *title=new QLabel("Keyboard Customization",header);headerLayout->addWidget(title);headerLayout->addStretch();
    auto *preset=new QLabel("Speed Editor Emulator",header);preset->setObjectName("lblPresetName");headerLayout->addWidget(preset);
    auto *arrow=new QPushButton("⌄",header);arrow->setObjectName("btnPresetSelectionButton");headerLayout->addWidget(arrow);
    auto *options=new QPushButton("⋯",header);options->setObjectName("btnKeyboardMappingOptions");headerLayout->addWidget(options);layout->addWidget(header);
    auto *keyboard=new QWidget(&editor);keyboard->setMinimumSize(900,180);keyboard->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);layout->addWidget(keyboard);
    auto *commands=new QWidget(&editor);commands->setMinimumHeight(150);layout->addWidget(commands,1);
    editor.resize(1050,500);editor.show();for(int i=0;i<5;++i)app.processEvents();
    Unbound::KeyboardCustomizationHeader::install(&editor,keyboard);for(int i=0;i<5;++i)app.processEvents();
    for(int width:{1050,1550,1200,1050}) {
        editor.resize(width,500);for(int i=0;i<10;++i)app.processEvents();
        assert(qAbs(header->width()-keyboard->width())<=1);
        assert(qAbs(header->geometry().center().x()-keyboard->geometry().center().x())<=1);
        assert(commands->width()>header->width());
        assert(preset->isVisible() && options->isVisible() && options->parentWidget()==header);
    }
    std::puts("Keyboard header and native preset controls retain centered keyboard width through resize");
}
