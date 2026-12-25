// SPDX-License-Identifier: MIT
#pragma once

namespace Unbound {
// A panel with expensive native content can follow the divider independently
// of the rate at which it refreshes its backing surface.
class PanelResizeParticipant {
public:
    virtual ~PanelResizeParticipant()=default;
    virtual void dividerResize(bool active)=0;
};
}
