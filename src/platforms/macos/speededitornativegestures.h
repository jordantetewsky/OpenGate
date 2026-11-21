// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"
#include "../../core/speededitorgesturesession.h"
#include <QApplication>
#include <QMetaMethod>
#include <QThread>
#include <cstring>
#include <new>

namespace Unbound {
// Owns Resolve's native detector instance and translates its signals. Timing,
// double-press recognition and timer cancellation remain in the native class.
class SpeedEditorNativeGestures final : public QObject, public SpeedEditorGestureSession {
public:
    static std::shared_ptr<SpeedEditorGestureSession> create(bool doublePress,Emit emitGesture) {
#if defined(__aarch64__)
        if(!qApp || QThread::currentThread()!=qApp->thread())return {};
        const auto &image=MacNativeImageVerification::supportedImage();
        if(!image.valid || !codeMatches(image.slide))return {};
        auto result=std::shared_ptr<SpeedEditorNativeGestures>(new SpeedEditorNativeGestures(image.slide,std::move(emitGesture)));
        result->storage=::operator new(0x50);
        reinterpret_cast<void (*)(void *,int)>(image.slide+0x1058a9cdcULL)(result->storage,doublePress?3:1);
        result->detector=reinterpret_cast<QObject *>(result->storage);
        std::uintptr_t vptr=0;std::memcpy(&vptr,result->storage,sizeof(vptr));
        if(vptr!=image.slide+0x11d4df648ULL ||
           QByteArray(result->detector->metaObject()->className())!="UiKeyDoublePressDetector")return {};
        const auto meta=result->detector->metaObject();
        const auto single=meta->indexOfSignal("SinglePressed()"),twice=meta->indexOfSignal("DoublePressed()");
        if(single<0 || twice<0)return {};
        const auto offset=QObject::staticMetaObject.methodCount();
        if(!QMetaObject::connect(result->detector,single,result.get(),offset,Qt::DirectConnection,nullptr) ||
           !QMetaObject::connect(result->detector,twice,result.get(),offset+1,Qt::DirectConnection,nullptr))return {};
        return result;
#else
        Q_UNUSED(doublePress);Q_UNUSED(emitGesture);return {};
#endif
    }
    ~SpeedEditorNativeGestures() override {
        if(detector) {
            QObject::disconnect(detector,nullptr,this,nullptr);
            reinterpret_cast<void (*)(void *)>(slide+0x1058a9dbcULL)(storage);
        }
        ::operator delete(storage);
    }
    void edge(bool pressed) override {
        down=pressed;
        reinterpret_cast<void (*)(void *,bool)>(slide+0x1058a9e5cULL)(storage,pressed);
    }
    int qt_metacall(QMetaObject::Call call,int method,void **arguments) override {
        method=QObject::qt_metacall(call,method,arguments);
        if(method<0)return method;
        if(call==QMetaObject::InvokeMetaMethod) {
            if(method<2) {
                int result=-1;std::memcpy(&result,static_cast<unsigned char *>(storage)+0x20,sizeof(result));
                // Result 3 also describes a released single tap awaiting a second
                // tap; the physical down state distinguishes that from a hold.
                if(method==1 && result==2)deliver("double_press");
                else if(method==0 && result==3 && down)deliver("hold");
                else if(method==0 && !down && (result==1 || result==3))deliver("press");
            }
            method-=2;
        }
        return method;
    }
private:
    SpeedEditorNativeGestures(std::uintptr_t slide,Emit callback):slide(slide),deliver(std::move(callback)) {}
    std::uintptr_t slide=0;
    void *storage=nullptr;
    QObject *detector=nullptr;
    bool down=false;
    Emit deliver;
    static bool codeMatches(std::uintptr_t slide) {
        struct Range {std::uintptr_t address;int size;const char *hash;};
        const Range ranges[]{
            {0x1058a9cdcULL,96,"fa0f34642641448f8f9a52cff9c904231ca351f2ace20932987e6bf2452c2939"},
            {0x1058a9e5cULL,1304,"98196ca46bb0817aed1751b0ed1b48482063c0d45e5d1379c4408b2f19ff7273"},
            {0x1058a9dbcULL,76,"0b3bbc014e3082f8d98a94628601cec5ee0ec0f668c3080feed648079acc47e0"},
            {0x1058aabecULL,664,"d6ce750c6863369b2d15aad7663554749c4955cb5570c0310cde82cacbff64d5"},
            {0x1058aa374ULL,544,"86ac1f33e02eb0c3ffa325aee6d3c648216742689739f0df8f44483095501fd8"}};
        for(const auto &range:ranges) {
            QByteArray bytes(range.size,Qt::Uninitialized);
            if(!MacNativeImageVerification::copyMemory(slide+range.address,bytes.data(),bytes.size()) ||
               QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()!=range.hash)return false;
        }
        return true;
    }
};
}
