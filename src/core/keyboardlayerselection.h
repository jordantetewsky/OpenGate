// SPDX-License-Identifier: MIT
#pragma once
#include <QKeySequence>
#include <QMetaMethod>
#include <QObject>
#include <functional>

namespace Unbound {
// Borrows the native layout's typed selection signal, without changing its
// keyboard diagram, selection handling, shortcuts or command model.
class KeyboardLayerSelection : public QObject {
public:
    explicit KeyboardLayerSelection(QObject *parent):QObject(parent){}
    std::function<void(QKeySequence)> selected;
    std::function<void(int)> modifiersOnly;
    bool bind(QObject *layout) {
        if(!layout || !layout->inherits("UiKeyboardLayout"))return false;
        const auto *meta=layout->metaObject();
        for(int i=meta->methodOffset();i<meta->methodCount();++i) {
            const auto method=meta->method(i);
            if(method.name()!="KeySelectionChanged" || method.methodType()!=QMetaMethod::Signal || method.parameterCount()!=2)continue;
            const auto types=method.parameterTypes();first=method.parameterType(0);second=method.parameterType(1);
            if(first!=QMetaType::Int && first!=QMetaType::QKeySequence)return false;
            if(second!=QMetaType::Int && second!=QMetaType::UInt && types[1]!="Qt::KeyboardModifiers")return false;
            modifiersType=types[1]=="Qt::KeyboardModifiers";
            return bool(QMetaObject::connect(layout,i,this,QObject::staticMetaObject.methodCount(),Qt::DirectConnection,nullptr));
        }
        return false;
    }
    int qt_metacall(QMetaObject::Call call,int id,void **args) override {
        id=QObject::qt_metacall(call,id,args);
        if(id<0)return id;
        if(call==QMetaObject::InvokeMetaMethod && id==0 && selected && args && args[1] && args[2]) {
            int key=0;
            if(first==QMetaType::QKeySequence) {const auto &sequence=*static_cast<QKeySequence *>(args[1]);if(sequence.count()==1)key=sequence[0];}
            else if(first==QMetaType::Int)key=*static_cast<int *>(args[1]);
            const int mods=modifiersType?int(*static_cast<Qt::KeyboardModifiers *>(args[2])):
                second==QMetaType::UInt?int(*static_cast<unsigned int *>(args[2])):*static_cast<int *>(args[2]);
            if((mods&~int(Qt::KeyboardModifierMask))==0){if(!key && modifiersOnly)modifiersOnly(mods);selected(key?QKeySequence(key|mods):QKeySequence());}
        }
        return call==QMetaObject::InvokeMetaMethod?id-1:id;
    }
private:
    int first=QMetaType::UnknownType,second=QMetaType::UnknownType;
    bool modifiersType=false;
};
}
