// SPDX-License-Identifier: MIT
#pragma once
#include <QString>
#include <functional>
#include <memory>

namespace Unbound {
// GUI-thread port for one owned button's native gesture detector. Dispatch and
// profile ownership stay in the runtime; platform code owns native construction.
class SpeedEditorGestureSession {
public:
    using Emit=std::function<void(const QString &)>;
    using Factory=std::function<std::shared_ptr<SpeedEditorGestureSession>(bool doublePress,Emit)>;
    virtual ~SpeedEditorGestureSession()=default;
    virtual void edge(bool pressed)=0;
};
}
