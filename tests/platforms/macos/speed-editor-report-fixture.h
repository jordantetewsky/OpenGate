// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/platforms/macos/speededitorreportlease.h"
namespace Unbound {
// Adopt a fake native callback body without bypassing production delivery,
// retirement, capture or generation handling. Admission itself is tested separately.
class SpeedEditorNativeReportTests {
public:
    static void registrationAdmission(bool value) {SpeedEditorReportLease::broker().owners=value?1:0;}
    static void callback(void *context,IOHIDReportCallback value) {
        static_cast<SpeedEditorReportLease::Session *>(context)->callback=value;
    }
    static void *publish(void *nativeContext,IOHIDReportCallback callback) {
        auto &s=SpeedEditorReportLease::broker();auto &session=s.sessions[s.used++];
        session.context=nativeContext;session.callback=callback;session.generation.store(s.used,std::memory_order_release);session.active=true;
        return &session;
    }
};
}
