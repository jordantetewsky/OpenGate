// SPDX-License-Identifier: MIT
#include "report-filter/ownershipchecks.h"
#include "report-filter/wheelchecks.h"
#include "report-filter/failurechecks.h"
#include "report-filter/replaychecks.h"
#include "report-filter/wheellifetimechecks.h"

int main(int argc,char **argv) {
    using namespace ReportFilterTests;
    ownershipChecks();wheelChecks();wheelLifetimeChecks();failureChecks();
    if(argc==2)replayChecks(argv[1]);else check(false,"captured replay path supplied");
    std::printf("speed editor report filtering: %d checks, %d failures\n",checks,failures);
    return failures?1:0;
}
