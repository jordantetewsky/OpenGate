// SPDX-License-Identifier: MIT
#pragma once
#include "speededitoroperationreader.h"

namespace Unbound::MacSpeedEditorSourcePlayer {
// Observes the Edit Source Viewer player through Resolve's current-player
// getter. A weak guard distinguishes object reuse without owning the model.
struct Observation {
    bool valid=false;
    QPointer<QObject> object;
    std::uintptr_t model=0;
    std::uintptr_t address()const {return reinterpret_cast<std::uintptr_t>(object.data());}
};
inline bool stillOwnsModel(const Observation &original) {
    if(!original.object || !original.model || !MacSpeedEditorOperationReader::guiThread() ||
       original.object->thread()!=QThread::currentThread())return false;
    std::uintptr_t model=0;
    return MacSpeedEditorOperationReader::read(original.address()+0x20,model) && model==original.model;
}
inline Observation current(int page) {
    if(page!=2 || !MacSpeedEditorOperationReader::guiThread())return {};
    const auto &image=MacNativeImageVerification::supportedImage();
    if(!image.valid)return {};
    using MacSpeedEditorOperationReader::read;
    std::uintptr_t main=0,views=0,edit=0;
    if(!read(image.slide+0x11df81660ULL,main) || !main ||
       !read(main+0x150,views) || !views || !read(views+0x78,edit) || !edit)return {};
    auto *object=reinterpret_cast<QObject *(*)(int)>(image.slide+0x102f0b9c0ULL)(1);
    if(!object)return {true,{},0};
    std::uintptr_t model=0;
    if(object->thread()!=QThread::currentThread() ||
       !read(reinterpret_cast<std::uintptr_t>(object)+0x20,model) || !model)return {};
    return {true,object,model};
}
}
