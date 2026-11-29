// SPDX-License-Identifier: MIT
#include "speed-editor-whole-runtime/mixednativechecks.h"
#include <cstdio>
int main(int argc,char **argv) {
    QApplication app(argc,argv);int checks=0,failures=0;
    const auto check=[&](bool pass,const char *message) {
        ++checks;if(!pass) {++failures;std::fprintf(stderr,"FAIL: %s\n",message);}
    };
    checkWholeMixedNativeAssignments(check);checkWholeMixedNativeModeDirections(check);
    std::printf("speed editor mixed Native runtime contract: %d checks, %d failures\n",checks,failures);
    return failures?1:0;
}
