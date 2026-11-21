// SPDX-License-Identifier: MIT
#include "../../core/input-customization/runtimeadmissionchecks.h"
#include "../../core/input-customization/wholereportadmissionchecks.h"
#include <QCoreApplication>
#include <cstdio>

int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);int failures=0;
    const auto check=[&](bool passed,const char *message){if(!passed){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}};
    OpenGateTest::checkRuntimeAdmission(check);
    OpenGateTest::checkWholeReportAdmission(check);
    std::printf("speed editor runtime admission failures=%d\n",failures);return failures?1:0;
}
