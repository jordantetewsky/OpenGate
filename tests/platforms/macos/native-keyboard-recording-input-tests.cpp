// SPDX-License-Identifier: MIT
#include <QTemporaryDir>
#include <cstdio>
#include "../../core/input-customization/nativeshortcutinputchecks.h"
int main(int argc,char **argv) {
    QApplication app(argc,argv);app.setQuitOnLastWindowClosed(false);
    QTemporaryDir files;qputenv("UNBOUND_DIAGNOSTICS_DIR",files.path().toUtf8());
    int failures=0;auto check=[&](bool ok,const char *why){if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",why);}};
    QWidget host;host.setAttribute(Qt::WA_DontShowOnScreen);host.show();
    OpenGateTest::nativeShortcutInputChecks(check,host,files.path()+"/Shortcuts.json");
    std::printf("native keyboard recording input failures=%d\n",failures);return failures?1:0;
}
