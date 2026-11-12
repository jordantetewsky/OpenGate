// SPDX-License-Identifier: MIT
#import <AppKit/AppKit.h>
#include "../../platform/nativekeyboardmenuroute.h"
#include "../../core/diagnostics.h"
#include "../../core/menutrackingcommand.h"
#include <QPointer>
#include <QTimer>
#include <memory>

// Lease this menu item's target/action, not Resolve's QAction connections or
// the application's dispatch method. Native validation and fallback survive.
@interface OpenGateKeyboardMenuTarget : NSObject <NSMenuItemValidation> {
@public
    NSMenuItem *item;
    id previousTarget;
    SEL previousAction;
    QPointer<QObject> owner;
    std::function<bool()> active;
    std::function<bool()> openPanel;
}
- (void)invoke:(id)sender;
@end
@implementation OpenGateKeyboardMenuTarget
- (void)invoke:(id)sender {
    if(!openPanel || !owner) {
        if(previousAction)[NSApp sendAction:previousAction to:previousTarget from:sender];
        return;
    }
    // Qt queues its native activated signal too. Keep the exact selected item
    // and fallback alive if opening the panel refreshes the application's menu.
    auto selected=std::shared_ptr<OpenGateKeyboardMenuTarget>([self retain],[](OpenGateKeyboardMenuTarget *value){[value release];});
    auto source=std::shared_ptr<NSObject>([sender retain],[](NSObject *value){[value release];});
    Unbound::MenuTrackingCommand::queue(owner,[selected,source]{
        if(!selected->owner || !selected->openPanel || !selected->active || !selected->active())return;
        const bool handled=selected->openPanel();
        Unbound::logEvent("keyboard.native-menu.invoked",{{"request_handled",handled},{"responder_chain",selected->previousTarget==nil}});
        if(!handled && selected->owner && selected->active() && selected->previousAction)
            [NSApp sendAction:selected->previousAction to:selected->previousTarget from:source.get()];
    });
}
- (BOOL)validateMenuItem:(NSMenuItem *)sender {
    // Qt deliberately leaves the target nil and resolves it through AppKit's
    // responder chain. Resolve the ORIGINAL selector, never our invoke: bridge.
    id validator=previousTarget ?: [NSApp targetForAction:previousAction to:nil from:sender];
    if([validator respondsToSelector:@selector(validateMenuItem:)])
        return [validator validateMenuItem:sender];
    if([validator respondsToSelector:@selector(validateUserInterfaceItem:)])
        return [validator validateUserInterfaceItem:sender];
    return validator && sender.enabled;
}
- (void)dealloc {
    [item release];[previousTarget release];[super dealloc];
}
@end

namespace Unbound {
class MacKeyboardMenuRoute final : public NativeKeyboardMenuRoute {
public:
    MacKeyboardMenuRoute(QObject *owner,std::function<bool()> open)
        : NativeKeyboardMenuRoute(owner),open(std::move(open)) {
        QPointer<MacKeyboardMenuRoute> alive(this);
        observer=[[NSNotificationCenter defaultCenter]
            addObserverForName:NSMenuDidBeginTrackingNotification object:nil queue:nil
            usingBlock:^(NSNotification *) {if(alive)alive->refresh();}];
        QTimer::singleShot(0,this,[this]{refresh();});
    }
    ~MacKeyboardMenuRoute() override {
        stopObserving();
        if(target) {
            if(target->item.target==target && target->item.action==@selector(invoke:)) {
                target->item.target=target->previousTarget;
                target->item.action=target->previousAction;
            }
            [target release];
        }
    }
    void abandonForQuit() override {
        stopped=true;stopObserving();open={};
        // Do not mutate AppKit's menu ownership while Resolve tears down.
        // Keep the tiny native fallback bridge alive until process exit.
        if(target){target->openPanel={};target=nil;}
    }
    void refresh() override {
        if(stopped)return;
        NSMutableArray *matches=[NSMutableArray array];find(NSApp.mainMenu,matches);
        if(matches.count!=1)return;
        NSMenuItem *item=matches.firstObject;
        if(target && target->item==item && item.target==target && item.action==@selector(invoke:))return;
        if(target) {
            if(target->item.target==target){target->item.target=target->previousTarget;target->item.action=target->previousAction;}
            [target release];target=nil;
        }
        if(!item.action)return;
        target=[[OpenGateKeyboardMenuTarget alloc] init];
        target->item=[item retain];target->previousTarget=[item.target retain];target->previousAction=item.action;
        target->owner=this;
        QPointer<MacKeyboardMenuRoute> alive(this);
        target->active=[alive]{return alive && !alive->stopped;};
        target->openPanel=[alive]{return alive && !alive->stopped && alive->open && alive->open();};
        item.target=target;item.action=@selector(invoke:);
        logEvent("keyboard.native-menu.leased",{{"responder_chain",target->previousTarget==nil}});
    }
private:
    static void find(NSMenu *menu,NSMutableArray *matches) {
        for(NSMenuItem *item in menu.itemArray) {
            // Qt retains destroyed merged application-menu items as hidden
            // rows. Neither they nor descendants of hidden menus are entries.
            if(item.hidden)continue;
            if([item.title isEqualToString:@"Keyboard Customization…"] ||
               [item.title isEqualToString:@"Keyboard Customization..."] ||
               [item.title isEqualToString:@"Keyboard Customization"])[matches addObject:item];
            if(item.submenu)find(item.submenu,matches);
        }
    }
    void stopObserving() {
        if(observer){[[NSNotificationCenter defaultCenter] removeObserver:observer];observer=nil;}
    }
    std::function<bool()> open;
    OpenGateKeyboardMenuTarget *target=nil;
    id observer=nil;
    bool stopped=false;
};
NativeKeyboardMenuRoute *createNativeKeyboardMenuRoute(QObject *owner,std::function<bool()> open) {
    return new MacKeyboardMenuRoute(owner,std::move(open));
}
}
